from pathlib import Path
import hashlib,json
root=Path(__file__).resolve().parents[1]
version='1.0.0'
variants=[]
for key,label in [('standard','普通'),('safe','Safe'),('fast','Fast')]:
 p=root/'dist/arm64-v8a'/f'libfscan_{key}.so'
 variants.append({'id':key,'name':label,'artifacts':{'arm64-v8a':{
  'url':f'https://github.com/AYssu/fs-plugin/releases/download/kernel-v{version}/{p.name}',
  'sha256':hashlib.sha256(p.read_bytes()).hexdigest(),'size':p.stat().st_size}}})
catalog={'schema':1,'plugins':[{'id':'fastscan-kernel','name':'FastScan 内核','summary':'提供普通、Safe 和 Fast 三种内核读写方式。','author':'AYssu',
 'version':version,'versionCode':1,'api':1,'minAppCode':5349,'requires':'ARM64 · Root · 已加载 FastScan KPM',
 'homepage':'https://github.com/AYssu/fs-plugin','variants':variants}]}
previous=json.loads((root/'catalog/index.json').read_text())
catalog['plugins'].extend(p for p in previous['plugins'] if p['id']!='fastscan-kernel')
(root/'catalog/index.json').write_text(json.dumps(catalog,ensure_ascii=False,indent=2)+'\n')
