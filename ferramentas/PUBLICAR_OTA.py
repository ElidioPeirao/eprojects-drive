"""Publish OTA assets to a PRIVATE GitHub release, without storing credentials.
Default: draft only. Use --publish explicitly after hardware validation.
Device token: Contents READ. This publishing helper requires Contents WRITE.
"""
import argparse,getpass,hashlib,json,sys,re
import urllib.request,urllib.error,urllib.parse
from pathlib import Path

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--tag',default='v3.0.0')
    parser.add_argument('--publish',action='store_true')
    args=parser.parse_args()
    root=Path(__file__).resolve().parent.parent
    product=(root/'firmware/NextionBluetooth/Product.h').read_text(encoding='utf-8-sig')
    panel=(root/'firmware/NextionBluetooth/PanelUi.h').read_text(encoding='utf-8-sig')
    firmware_version=re.search(r'PRODUCT_VERSION\s+"([^"]+)"',product).group(1)
    if args.tag.removeprefix('v')!=firmware_version:raise RuntimeError('Tag difere da versao do firmware do pacote.')
    ui_version=int(re.search(r'PRODUCT_UI_VERSION\s+(\d+)',product).group(1))
    ui_signature=int(re.search(r'UI_SIGNATURE\s*=\s*(\d+)',panel).group(1))
    token=getpass.getpass('Token GitHub de publicacao (Contents: write, entrada oculta): ')
    base='https://api.github.com/repos/ElidioPeirao/eprojects-drive'
    def api(url,method='GET',data=None,content_type='application/vnd.github+json'):
        assert url.startswith(base+'/') or url.startswith('https://uploads.github.com/repos/ElidioPeirao/eprojects-drive/')
        if isinstance(data,dict):data=json.dumps(data).encode()
        request=urllib.request.Request(url,data=data,method=method,headers={
            'Authorization':'Bearer '+token,'Accept':'application/vnd.github+json',
            'Content-Type':content_type,'User-Agent':'DRIVE-OTA-Publisher/3.0.0',
            'X-GitHub-Api-Version':'2022-11-28'})
        try:
            with urllib.request.urlopen(request,timeout=120) as response:
                result=response.read();return json.loads(result) if result else None
        except urllib.error.HTTPError as exc:
            if exc.code==404 and method=='GET':return None
            raise RuntimeError('GitHub HTTP '+str(exc.code)+'; confira permissao e estado da release.') from None
    release=api(base+'/releases/tags/'+urllib.parse.quote(args.tag,safe=''))
    if release and not release['draft']:
        raise RuntimeError('A release ja foi publicada. Nao sera alterada; use outra tag para outro pacote.')
    if not release:
        release=api(base+'/releases','POST',dict(tag_name=args.tag,name='DRIVE '+args.tag,
            draft=True,prerelease=False,body='Atualizacao Wi-Fi/microSD; somente layout esp32-classic-recovery-v1.'))
    upload=release['upload_url'].split('{')[0]
    assets=release.get('assets',[])
    def asset(path,max_size):
        data=path.read_bytes();digest=hashlib.sha256(data).hexdigest()
        if not 4096<=len(data)<=max_size:raise RuntimeError('Tamanho invalido: '+path.name)
        existing=[a for a in assets if a['name']==path.name]
        if existing:
            item=existing[0]
            if item.get('digest')!='sha256:'+digest or item.get('size')!=len(data):
                raise RuntimeError('Asset existente diferente/nao verificavel: '+path.name)
        else:
            item=api(upload+'?name='+urllib.parse.quote(path.name),'POST',data,'application/octet-stream')
        if item.get('size')!=len(data):raise RuntimeError('Upload incompleto: '+path.name)
        return dict(url=item['url'],size=len(data),sha256=digest)
    manifest=dict(format='drive-sd-update-v1',target='esp32-classic-recovery-v1',
        nextion='NX4832T035_011',version=args.tag.removeprefix('v'),uiVersion=ui_version,uiSignature=ui_signature,
        firmware=asset(root/'instalacao/firmware.bin',0x1c0000),
        ihm=asset(root/'ihm/EPROJECTS_DRIVE_2_1_0.tft',16777216))
    output=root/'drive-ota.json'
    output.write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8')
    old=[a for a in assets if a['name']==output.name]
    if old:api(base+'/releases/assets/'+str(old[0]['id']),'DELETE')
    api(upload+'?name=drive-ota.json','POST',output.read_bytes(),'application/json')
    if args.publish:api(base+'/releases/'+str(release['id']),'PATCH',dict(draft=False))
    print('Release '+('publicada' if args.publish else 'preparada como RASCUNHO')+'. Nenhum token foi salvo.')

if __name__=='__main__':
    try:main()
    except Exception as exc:
        print('Publicacao nao concluida: '+str(exc),file=sys.stderr)
        sys.exit(1)
