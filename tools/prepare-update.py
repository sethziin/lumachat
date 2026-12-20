"""Prepare public Worker assets; does not upload anything or export a private key."""
from pathlib import Path
import hashlib,json,re,shutil
root=Path(__file__).resolve().parents[1];header=(root/'version.h').read_text();version='.'.join(re.search(r'^#define LUMA_VERSION_'+part+r' (\d+)$',header,re.M)[1] for part in ['MAJOR','MINOR','PATCH'])
exe=root/'dist'/version/f'LumaChat-{version}.exe';data=exe.read_bytes();public=root/'site/public';release=public/'releases'/version;release.mkdir(parents=True,exist_ok=True);target=release/exe.name
if target.exists() and target.read_bytes()!=data:raise SystemExit('Refusing to change an existing hosted release. Bump version.h.')
shutil.copyfile(exe,target);(public/'stable').mkdir(exist_ok=True)
manifest={'schema':1,'app':'LumaChat','channel':'stable','platform':'windows-x64','version':version,'url':f'https://lumachat-updates.lpn688c.workers.dev/releases/{version}/{exe.name}','size':len(data),'sha256':hashlib.sha256(data).hexdigest()}
notes=[];active=False
for line in (root/'CHANGELOG.md').read_text(encoding='utf-8').splitlines():
    if line.startswith('## '):
        if active:break
        active=line[3:].strip()==version
    elif active and line.startswith('- '):notes.append(line[2:].strip())
manifest['notes']=notes[:8] or ['Melhorias de estabilidade e correções no aplicativo.']
(root/'build/update-payload.json').write_text(json.dumps(manifest,separators=(',',':')),encoding='utf-8');print(version)
