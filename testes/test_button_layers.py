from pathlib import Path
import io,re,json
from PIL import Image,ImageDraw
import hmi_binario as h
r=Path(__file__).resolve().parent.parent
after=h.read_hmi((r/'ihm/EPROJECTS_DRIVE_3_0_3.HMI').read_bytes());before=dict(after)
regression=json.loads((r/'testes/button_repaint_regression.json').read_text(encoding='utf-8'))
for key,line in regression['removedBackgroundRepaints']:
 hd,parts=h.read_page(before[key]);parts[0][1]['codesloadend'].append(line);before[key]=h.write_page(hd,parts,hd[24:40].split(b'\0')[0].decode())
def compose(items,page):
 _,parts=h.read_page(items[f'{page}.pa']);im=Image.new('RGB',(480,320),(8,12,16));lookup={a['objname'][2].decode():a for a,e in parts};n=lambda a,k:int.from_bytes(a[k][2],'little')
 for a,e in parts[1:]:
  if n(a,'type')==112:
   raw=items[str(n(a,'pic'))+'.is'];p=raw.index(b'\x89PNG');tile=Image.open(io.BytesIO(raw[p:])).convert('RGB');im.paste(tile,(n(a,'x'),n(a,'y')))
  elif n(a,'type')==116:
   c=n(a,'bco');color=((c>>11)*255//31,((c>>5)&63)*255//63,(c&31)*255//31);ImageDraw.Draw(im).rectangle((n(a,'x'),n(a,'y'),n(a,'endx'),n(a,'endy')),fill=color)
 for line in parts[0][1].get('codesloadend',[]):
  m=re.fullmatch(r'(bp\w+)\.txt=""',line)
  if m:
   a=lookup[m[1]];c=n(a,'bco');color=((c>>11)*255//31,((c>>5)&63)*255//63,(c&31)*255//31);ImageDraw.Draw(im).rectangle((n(a,'x'),n(a,'y'),n(a,'endx'),n(a,'endy')),fill=color)
 return im,parts,lookup
fixed=0
for page in range(40,48):
 old,_,_=compose(before,page);new,parts,lookup=compose(after,page)
 assert not any(re.fullmatch(r'bp\w+\.txt=""',line) for line in parts[0][1]['codesloadend'])
 for name,a in lookup.items():
  if name.startswith('p') and 'b'+name in lookup:
   n=lambda k:int.from_bytes(a[k][2],'little');raw=after[str(n('pic'))+'.is'];tile=Image.open(io.BytesIO(raw[raw.index(b'\x89PNG'):])).convert('RGB');box=(n('x'),n('y'),n('endx')+1,n('endy')+1)
   assert new.crop(box).tobytes()==tile.tobytes(),(page,name)
   assert old.crop(box).tobytes()!=tile.tobytes(),(page,name,'old bug not reproduced')
   fixed+=1
 if page==40:
  (r/'previas').mkdir(exist_ok=True);old.save(r/'previas/antes_camadas.png');new.save(r/'previas/depois_camadas.png')
assert fixed==22
code=(r/'recovery/DriveRecovery/NativeUi.h').read_text(encoding='utf-8');assert '{"b","l","r",""}' in code
assert 'if(show)cmd(String("ref ")+name)' in code
print('PASS: reproduced caption erasure in old HMI; all 22 button captions survive initialization in new HMI; visibility puts captions last. Software compositor only.')
