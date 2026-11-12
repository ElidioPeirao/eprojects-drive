"""Build release metadata AFTER uploading the two payload assets to GitHub.
No tokens accepted, stored, or logged. Supply the release's JSON obtained locally.
"""
import argparse,json,hashlib
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('--release-json',type=Path,required=True)
p.add_argument('--firmware',type=Path,required=True)
p.add_argument('--tft',type=Path,required=True)
p.add_argument('--version',required=True)
p.add_argument('--ui-version',type=int,required=True)
p.add_argument('--ui-signature',type=int,required=True)
p.add_argument('--output',type=Path,required=True)
a=p.parse_args()
release=json.loads(a.release_json.read_text(encoding='utf-8-sig'))
def payload(path,max_size):
    assert path.is_file(),path
    data=path.read_bytes();assert 4096<=len(data)<=max_size,'Tamanho incompativel'
    assets=[x for x in release['assets'] if x['name']==path.name]
    assert len(assets)==1,'Envie primeiro o arquivo como asset da release'
    asset=assets[0]
    assert asset['size']==len(data),'Tamanho publicado difere do arquivo local'
    url=asset['url']
    assert url.startswith('https://api.github.com/repos/ElidioPeirao/eprojects-drive/releases/assets/')
    return dict(url=url,size=len(data),sha256=hashlib.sha256(data).hexdigest())
manifest=dict(format='drive-sd-update-v1',target='esp32-classic-recovery-v1',nextion='NX4832T035_011',version=a.version,uiVersion=a.ui_version,uiSignature=a.ui_signature,
              firmware=payload(a.firmware,0x1c0000),ihm=payload(a.tft,16777216))
assert a.output.name=='drive-ota.json'
a.output.write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8')
print('Manifesto criado; publique drive-ota.json na mesma release.')
