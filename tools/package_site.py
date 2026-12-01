"""Create installer integrity/provenance metadata from staged factory images."""
import argparse,hashlib,json
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('--site',type=Path,default=Path('web'));p.add_argument('--source',required=True);p.add_argument('--run',required=True);a=p.parse_args()
installer=a.site/'install';boards=json.loads((installer/'boards.json').read_text());records=[];sums=[]
for b in boards:
 d=installer/'firmware'/b['id'];mp=d/'manifest.json'
 if not mp.exists():continue
 m=json.loads(mp.read_text());parts=[]
 for build in m['builds']:
  for part in build['parts']:
   f=d/part['path'];data=f.read_bytes();sha=hashlib.sha256(data).hexdigest();relative=f.relative_to(installer).as_posix();sums.append(sha+'  '+relative);parts.append({'path':relative,'sha256':sha,'bytes':len(data),'offset':part['offset']})
 record={'board':b['id'],'version':m['version'],'source_commit':a.source,'build_run':a.run,'validation':b['status'],'parts':parts}
 ota_path=d/'ota.json'
 if ota_path.exists():
  ota=json.loads(ota_path.read_text(encoding='utf-8'))
  if ota['board']!=b['id'] or ota['version']!=m['version']:raise SystemExit('OTA identity mismatch: '+b['id'])
  image=d/ota['file'];data=image.read_bytes();sha=hashlib.sha256(data).hexdigest()
  if sha!=ota['sha256'] or len(data)!=ota['bytes'] or data[0]!=0xE9:raise SystemExit('Invalid OTA image: '+b['id'])
  sums.append(sha+'  '+image.relative_to(installer).as_posix());record['ota']=ota
 records.append(record)
(installer/'release.json').write_text(json.dumps({'product':'Klipper SmartDeck','channel':'development preview','boards':records},indent=2)+'\n')
(installer/'SHA256SUMS.txt').write_text('\n'.join(sums)+'\n')
print('Packaged',len(records),'boards; hashes calculated from published bytes.')
