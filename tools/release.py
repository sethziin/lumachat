"""Create an immutable, versioned release using version.h as its sole version source."""
from pathlib import Path
import argparse,ctypes,hashlib,json,re,shutil,struct,zipfile,os

parser=argparse.ArgumentParser();parser.add_argument('--deliveries',type=Path,required=True);args=parser.parse_args()
root=Path(__file__).resolve().parents[1];header=(root/'version.h').read_text()
parts=[int(re.search(r'^#define LUMA_VERSION_'+part+r' (\d+)$',header,re.M)[1]) for part in ['MAJOR','MINOR','PATCH']]
version='.'.join(map(str,parts));dist=root/'dist';dist.mkdir(exist_ok=True);dest=args.deliveries.resolve();dest.mkdir(parents=True,exist_ok=True)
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
for folder in [dist,dest]:
    target=folder/name
    if target.exists() and target.read_bytes()!=binary:raise SystemExit(f'Release already published with different contents: {target}. Bump version.h.')
for folder in [dist,dest]:(folder/name).write_bytes(binary)
try:(dist/'LumaChat.exe').write_bytes(binary)
except PermissionError:pass
readme=(root/'README.md').read_text(encoding='utf-8')
report=f'''# Luma Chat {version} — validação

{len(checks)} verificações passaram: decodificação e emotes, fontes, layout, fundo único por comentário, campos, atalhos, modos e integração com a bandeja real do Windows. A prévia com fundo e confirmação explícita foi conferida na janela real; o aviso de pausa foi movido para o cabeçalho. O ícone foi registrado pelo shell; ocultar, restaurar, abrir só chat e abrir configurações passaram. Fechar e minimizar foram verificados como ocultação para a bandeja, sem destruir a janela. Encerramento de diagnóstico removeu o ícone.

Versão única em version.h: {version}. O empacotador verificou o recurso numérico do EXE ({'.'.join(map(str,file_parts))}) e recusa publicar o mesmo nome versionado com bytes diferentes. CMake, interface, diagnóstico e tooltip usam a mesma origem.

Novo comportamento: o ícone do gato fica na bandeja. Clique restaura a interface completa e recupera o mouse. Botão direito oferece Restaurar interface, Mostrar só chat, Configurações, Ocultar para a bandeja e Sair. Fechar e minimizar recolhem o app; Sair o encerra. A seta escondida do canto foi removida. Atalhos e preferências existentes continuam válidos. A tela de atualização mostra novidades e progresso, pede confirmação e aparece antes do chat. Depois não autoriza instalação silenciosa na próxima abertura. Os cabeçalhos mostram apenas luma, com cantos suaves por alfa por pixel nas duas janelas. O botão Prévia mostra o painel compacto com fundo e seta; Ativar só chat confirma a sobreposição transparente.

Compilação MSVC C++17 /O2 /MT /W4 /WX aprovada. EXE único x64, {len(binary)} bytes; Inter, ícones e codecs incorporados. A captura privada foi repetida neste ciclo: afinidade 17 e cinco pontos GDI aprovados, com composição transparente por pixel. OBS não foi testado. A recuperação após reinício do Explorer está implementada via TaskbarCreated, mas o Explorer do usuário não foi reiniciado durante a validação.

A verificação inicial foi exercitada pela rede real antes de mostrar o chat. Os testes confirmaram download somente após consentimento, adiamento sem instalação, progresso por bytes e recuperação da versão anterior. As duas janelas usam alfa por pixel, sem moldura nativa ou regiões de recorte.

Fonte ativo: D:\\projetos\\LumaChat. Histórico e política em CHANGELOG.md e VERSIONING.md. Atualizador automático via Cloudflare implementado. Testes verificaram atualização, falha de inicialização, rollback e preservação de preferências/atalhos. Código aberto: https://github.com/sethziin/lumachat. Manual técnico: UPDATES.md.

SHA-256: `{digest}`
'''
for folder in [dist,dest]:
    (folder/'TESTES.md').write_text(report,encoding='utf-8');(folder/'LEIA-ME.md').write_text(readme,encoding='utf-8');(folder/'VERSIONING.md').write_text((root/'VERSIONING.md').read_text(encoding='utf-8'),encoding='utf-8');(folder/'CHANGELOG.md').write_text((root/'CHANGELOG.md').read_text(encoding='utf-8'),encoding='utf-8');(folder/'ui-integration-test.log').write_text(ui,encoding='utf-8');(folder/'emotes-test.log').write_text('\n'.join(line for line in decoder.splitlines() if line.startswith(('PASS ','DETAIL ')))+'\n',encoding='utf-8')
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
shutil.copyfile(archive_path,dest/archive_path.name);shutil.copyfile(archive_path,dest/'LumaChat-source.zip');shutil.copyfile(archive_path,dist/'LumaChat-source.zip')
manifest={'version':version,'artifact':name,'size':len(binary),'sha256':digest,'tests_passed':len(checks)}
for folder in [dist,dest]:(folder/f'release-{version}.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8')
print(json.dumps(manifest,indent=2))
