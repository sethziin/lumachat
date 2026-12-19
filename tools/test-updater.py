from pathlib import Path
import configparser,hashlib,json,os,secrets,shutil,subprocess,time

root=Path(__file__).resolve().parents[1];exe=root/'build/LumaChat.exe';fixtures=root/'build/updater-fixtures';fixtures.mkdir(exist_ok=True)
parts=[]
import re
for part in ('MAJOR','MINOR','PATCH'):parts.append(int(re.search(r'^#define LUMA_VERSION_'+part+r' (\d+)$',(root/'version.h').read_text(),re.M)[1]))
version='.'.join(map(str,parts));data=exe.read_bytes();manifest={'schema':1,'app':'LumaChat','channel':'stable','platform':'windows-x64','version':version,'url':f'https://lumachat-updates.lpn688c.workers.dev/releases/{version}/LumaChat-{version}.exe','size':len(data),'sha256':hashlib.sha256(data).hexdigest(),'notes':['Confirmação antes da instalação.','Barra de progresso e novidades da versão.']}
def sign(name,values):
    source=fixtures/(name+'.payload.json');destination=fixtures/(name+'.json');source.write_text(json.dumps(values,separators=(',',':')),encoding='utf-8')
    subprocess.run([shutil.which('pwsh') or 'powershell','-NoProfile','-File',str(root/'tools/sign-update.ps1'),'-Manifest',str(source),'-Output',str(destination)],check=True,stdout=subprocess.DEVNULL)
    return destination
valid=sign('valid',manifest);sign('wrong-host',manifest|{'url':'https://example.com/untrusted.exe'});sign('oversize',manifest|{'size':33*1024*1024})
future='.'.join(map(str,[parts[0],parts[1],parts[2]+1]));sign('wrong-version',manifest|{'version':future,'url':f'https://lumachat-updates.lpn688c.workers.dev/releases/{future}/LumaChat-{future}.exe'})
result=subprocess.run([str(root/'build/updater-tests.exe'),str(fixtures),str(exe)],text=True,capture_output=True);print(result.stdout,end='');(fixtures/'unit.log').write_text(result.stdout,encoding='utf-8');result.check_returncode()
appdata=Path(os.environ['LOCALAPPDATA'])/'LumaChat';cache=appdata/'updates-test';cache.mkdir(parents=True,exist_ok=True);settings=appdata/'settings-test.ini';normal=appdata/'settings.ini';original_test=settings.read_bytes() if settings.exists() else None;original_normal=normal.read_bytes() if normal.exists() else None
golden='[view]\nchannel=theaquarelly\nbackground=37\nfont=19\nanimate_emotes=0\nline_background=0\ntop=0\n[keys]\nbind0_key=118\nbind0_mods=3\nbind1_key=119\nbind1_mods=3\nbind2_key=120\nbind2_mods=3\nbind3_key=121\nbind3_mods=0\n[custom]\nkeep_me=preserved\n'
def ini(text):
    cfg=configparser.ConfigParser();cfg.read_string(text);return {s:dict(cfg[s]) for s in cfg.sections()}
def wait_for(condition,timeout=40):
    until=time.monotonic()+timeout
    while time.monotonic()<until:
        value=condition()
        if value:return value
        time.sleep(.1)
    raise TimeoutError('Updater integration timed out')
prior=[]
for prior_path in [*(root/"dist").glob("LumaChat-*.exe"), *(root/"site/public/releases").glob("*/LumaChat-*.exe")]:
    match=re.fullmatch(r"LumaChat-(\d+)\.(\d+)\.(\d+)\.exe",prior_path.name)
    if match:
        numbers=tuple(map(int,match.groups()))
        if (3,2,0)<=numbers<tuple(parts):prior.append((numbers,prior_path))
previous=max(prior)[1] if prior else None
lines=[]
def passed(text):lines.append('PASS '+text);print(lines[-1],flush=True)
try:
    if previous:passed("Migration uses the original updater from "+previous.name)
    for failure in (False,True):
        case=fixtures/('rollback' if failure else 'success');case.mkdir(exist_ok=True);target=case/'LumaChat.exe';old=previous.read_bytes() if previous else data+b'LUMA_OLD_FIXTURE';target.write_bytes(old);settings.write_text(golden,encoding='utf-8');(cache/f'LumaChat-{version}.exe').write_bytes(data)
        parent_file=cache/'parent.json';parent_file.unlink(missing_ok=True)
        parent=subprocess.Popen([str(target),'--hold-updater-fixture','--updater-test'],cwd=case)
        def parent_info():
            try:
                value=json.loads(parent_file.read_text());return value if value['parent']==parent.pid else None
            except (OSError,ValueError):return None
        metadata=wait_for(parent_info);token=secrets.token_hex(16);job=metadata|{'token':token,'envelope':valid.read_text(),'test':True,'fail_health':failure};(cache/f'job-{token}.json').write_text(json.dumps(job),encoding='utf-8')
        helper=subprocess.Popen([str(previous or exe),'--apply-update',token,'--updater-test'],cwd=case)
        wait_for(lambda:(cache/f'waiting-{token}').exists());parent.terminate();parent.wait(timeout=5);code=helper.wait(timeout=40)
        outcome=json.loads((cache/f'result-{token}.json').read_text())
        if failure:
            assert code==12 and not outcome['ok'] and outcome['rollback'];assert target.read_bytes()==old;passed('Failed new startup restores the previous executable')
        else:
            assert code==0 and outcome['ok'];assert target.read_bytes()==data;assert (case/'LumaChat.exe.previous').read_bytes()==old;passed('Updater replaces the EXE and verifies successful startup')
        wait_for(lambda:ini(settings.read_text(encoding='utf-8-sig'))==ini(golden));assert ini(settings.read_text(encoding='utf-8-sig'))==ini(golden);passed('Channel appearance and every custom keybinding survive '+('rollback' if failure else 'update'))
    assert (normal.read_bytes() if normal.exists() else None)==original_normal;passed('Real user settings remain byte-for-byte unchanged by updater tests')
finally:
    # Wait for the rollback health-check child, which closes itself after initialization.
    time.sleep(2)
    if original_test is None:settings.unlink(missing_ok=True)
    else:settings.write_bytes(original_test)
(fixtures/'integration.log').write_text('\n'.join(lines)+'\n',encoding='utf-8')

