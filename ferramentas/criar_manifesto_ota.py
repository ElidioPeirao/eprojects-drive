"""Create the v2 manifest only from uploaded, digest-verified GitHub release assets.
Usage: python criar_manifesto_ota.py release-assets.json drive-ota.json
No token is read or stored by this script.
"""
from pathlib import Path
import hashlib,json,re,sys
r=Path(__file__).resolve().parent.parent
release=json.loads(Path(sys.argv[1]).read_text(encoding='utf-8-sig'))
assets=release.get('assets',[]) if isinstance(release,dict) else release
version=re.search(r'#define PRODUCT_VERSION "([^"]+)"',(r/'firmware/NextionBluetooth/Product.h').read_text(encoding='utf-8')).group(1)
if isinstance(release,dict) and 'tag_name' in release:assert release['tag_name']=='v'+version
out={'format':'drive-sd-update-v2','target':'esp32-classic-recovery-v1','nextion':'NX4832T035_011','version':version,'uiVersion':3003,'uiSignature':142362085,'maintenanceProtocol':1}
for key,path,cap in [('firmware','instalacao/firmware.bin',0x1c0000),('ihm','ihm/EPROJECTS_DRIVE_3_0_3.tft',16000000),('maintenance','instalacao/recovery.bin',0x140000),('dtcLibrary','cartao/drive-dtc/library.bin',8*1024*1024)]:
 p=r/path;data=p.read_bytes();sha=hashlib.sha256(data).hexdigest();found=[a for a in assets if a.get('name')==p.name];assert len(found)==1,p.name
 a=found[0];assert 0<len(data)<=cap and a.get('size')==len(data) and a.get('digest')=='sha256:'+sha,p.name
 assert re.fullmatch(r'https://api.github.com/repos/ElidioPeirao/eprojects-drive/releases/assets/[0-9]+',a.get('url',''))
 out[key]={'url':a['url'],'size':len(data),'sha256':sha}
data_meta=json.loads((r/'biblioteca/MANIFESTO.json').read_text(encoding='utf-8'))
assert out['dtcLibrary']['sha256']==data_meta['sha256'] and out['dtcLibrary']['size']==data_meta['bytes']
out['dtcLibrary'].update(format=data_meta['format'],catalogCRC=data_meta['catalogCRC'],version=data_meta['version'])
Path(sys.argv[2]).write_text(json.dumps(out,indent=2)+'\n',encoding='utf-8')
print('Manifesto v2 verificado: firmware + IHM + maintenance + biblioteca DTC; nenhuma credencial incluida.')
