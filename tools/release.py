"""Create an immutable, versioned release using version.h as its sole version source."""
from pathlib import Path
import argparse,ctypes,hashlib,json,re,shutil,struct,zipfile,os

parser=argparse.ArgumentParser();parser.add_argument('--deliveries',type=Path);args=parser.parse_args()
root=Path(__file__).resolve().parents[1];header=(root/'version.h').read_text()
parts=[int(re.search(r'^#define LUMA_VERSION_'+part+r' (\d+)$',header,re.M)[1]) for part in ['MAJOR','MINOR','PATCH']]
version='.'.join(map(str,parts));dist=root/'dist'/version;dist.mkdir(parents=True,exist_ok=True);dest=args.deliveries.resolve() if args.deliveries else None
binary_path=root/'build/LumaChat.exe';binary=binary_path.read_bytes();digest=hashlib.sha256(binary).hexdigest()
api=ctypes.windll.version;size=api.GetFileVersionInfoSizeW(str(binary_path),None);assert size
buffer=ctypes.create_string_buffer(size);assert api.GetFileVersionInfoW(str(binary_path),0,size,buffer)
pointer=ctypes.c_void_p();length=ctypes.c_uint();api.VerQueryValueW.argtypes=[ctypes.c_void_p,ctypes.c_wchar_p,ctypes.POINTER(ctypes.c_void_p),ctypes.POINTER(ctypes.c_uint)]
assert api.VerQueryValueW(buffer,'\\',ctypes.byref(pointer),ctypes.byref(length))
fields=struct.unpack_from('<6I',ctypes.string_at(pointer,length.value));ms,ls=fields[2:4];file_parts=[ms>>16,ms&65535,ls>>16,ls&65535];assert file_parts==parts+[0],(file_parts,parts)
logs=root/'tests/results'/('release-'+version);decoder=(logs/'decoder.log').read_text(encoding='utf-8',errors='replace');ui=(logs/'ui.log').read_text(encoding='utf-8')
checks=[line for log in [decoder,ui] for line in log.splitlines() if line.startswith(('PASS ','FAIL '))]
assert checks and all(line.startswith('PASS ') for line in checks) and 'UI_INTEGRATION_RESULT failures=0' in ui
updater_logs=root/"build/updater-fixtures"
if (updater_logs/"unit.log").exists():
    envelope=json.loads((updater_logs/"valid.json").read_text(encoding="utf-8-sig"));tested=json.loads(envelope["payload"]);assert tested["sha256"]==digest,"Updater test fixture is stale"
    extra=(updater_logs/"unit.log").read_text()+(updater_logs/"integration.log").read_text();more=[line for line in extra.splitlines() if line.startswith(("PASS ","FAIL "))];assert more and all(line.startswith("PASS ") for line in more);checks+=more
instance_logs=root/'build/single-instance-tests'
assert (instance_logs/'binary.sha256').read_text().strip()==digest,'Single-instance tests are stale'
instance_checks=(instance_logs/'results.log').read_text().splitlines()
assert len(instance_checks)>=7 and all(line.startswith('PASS ') for line in instance_checks)
checks+=instance_checks
name=f'LumaChat-{version}.exe'
target=dist/name
if target.exists() and target.read_bytes()!=binary:
    raise SystemExit(f'Immutable release already exists: {target}. Bump version.h.')
target.write_bytes(binary)
report=f"""# Luma {version} — validação

{len(checks)} verificações aprovadas: emotes, fontes, interface, atalhos, bandeja, transparência, consentimento de atualização, migração, rollback e instância única.

Compilação C++17 /O2 /MT /W4 /WX. Recurso de versão do EXE: {'.'.join(map(str,file_parts))}.

SHA-256: `{digest}`

Relatórios detalhados nesta pasta. Testes de rede/captura adicionais, quando executados, têm seus próprios registros. OBS não foi testado.
"""
(dist/'TESTES.md').write_text(report,encoding='utf-8')
for filename in ['README.md','CHANGELOG.md','VERSIONING.md','UPDATES.md','LICENCAS.txt']:
    shutil.copyfile(root/filename,dist/filename)
evidence=dist/'validation';evidence.mkdir(exist_ok=True)
(evidence/'interface.log').write_text(ui,encoding='utf-8')
(evidence/'emotes.log').write_text('\n'.join(checks)+'\n',encoding='utf-8')
for filename in ['unit.log','integration.log']:
    shutil.copyfile(updater_logs/filename,evidence/('updater-'+filename))
shutil.copyfile(instance_logs/'results.log',evidence/'single-instance.log')
archive_path=dist/f'LumaChat-source-{version}.zip'
if not archive_path.exists():
    with zipfile.ZipFile(archive_path,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as archive:
        for base,dirs,files in os.walk(root):
            relative_base=Path(base).relative_to(root)
            dirs[:]=[name for name in dirs if name not in ["build","dist",".git","node_modules",".wrangler","__pycache__",".publisher"] and not (relative_base==Path("tests") and name in ["fixtures","results"]) and not (relative_base==Path("site/public") and name in ["releases","stable"])]
            for filename in files:
                path=Path(base)/filename;relative=path.relative_to(root)
                if path.suffix.lower() in [".log",".obj",".res",".exe",".zip",".dpapi",".pem",".pfx",".key"] or filename.startswith(".env"):continue
                archive.write(path,relative.as_posix())
manifest={'version':version,'artifact':name,'size':len(binary),'sha256':digest,'tests_passed':len(checks)}
(dist/'release.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8')
if dest:
    dest.mkdir(parents=True,exist_ok=True)
    shutil.copyfile(target,dest/'LumaChat.exe')
print(json.dumps(manifest,indent=2))
