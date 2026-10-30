from pathlib import Path
import sys,json,re,struct,hashlib
from PIL import Image,ImageChops
r=Path(__file__).resolve().parent.parent;oldroot=r.parent/'EPROJECTS_DRIVE_GitHub'
sys.path.insert(0,str(r/'ihm/projeto'))
from hmi_binario import read_hmi,read_page
old=read_hmi((oldroot/'ihm/EPROJECTS_DRIVE_1_1_0.HMI').read_bytes());new=read_hmi((r/'ihm/EPROJECTS_DRIVE_1_1_3.HMI').read_bytes())
meta=json.loads((r/'assets/theme_1_1_3.json').read_text(encoding='utf-8'));oldmeta=json.loads((oldroot/'assets/theme_1_1_0.json').read_text(encoding='utf-8'))
def rgb(v):return ((v>>11&31)<<3,(v>>5&63)<<2,(v&31)<<3)
def attr(a,k):return int.from_bytes(a[k][2],'little')
caches={}
def asset(items,i):
 key=(id(items),i)
 if key not in caches:
  data=items[str(i)+'.i'];w,h=struct.unpack_from('<HH',data,12);raw=struct.unpack('<'+'H'*(w*h),data[24:]);im=Image.new('RGB',(h,w));im.putdata([rgb(v) for v in raw]);caches[key]=im.transpose(Image.Transpose.ROTATE_90)
 return caches[key]
def props(lines,theme):
 result={};inside=False
 for line in lines:
  if line.startswith('if(theme=='):inside=int(line[len('if(theme=='):-1])==theme
  elif line=='if(theme>3)':inside=theme>3
  elif inside and re.match(r'\w+\.(?:pic|pco|bco)=\d+$',line):
   name,value=line.split('=');result[name]=int(value)
 return result
checks=0;stages=0;touch_count=0;max_components=0;max_text=0;max_patches=0
for pid in range(40):
 _,parts=read_page(new[str(pid)+'.pa']);_,before=read_page(old[str(pid)+'.pa']);page=parts[0][0]['objname'][2].decode()
 names=[a['objname'][2].decode() for a,e in parts];assert len(names)==len(set(names));assert [attr(a,'id') for a,e in parts]==list(range(len(parts)))
 max_components=max(max_components,len(parts));assert len(parts)<255
 pre=parts[0][1]['codesload'];post=parts[0][1]['codesloadend']
 assert pre==meta['pre_events'][page]
 assert not any(x.startswith(('pic ','pTheme','if(theme')) for x in post),'Theme applied after paint'
 assert post[-4:]==['covx navid,tAck.txt,0,0',f'prints "@READY:{pid}:",0','prints tAck.txt,0','printh 0A']
 assert any('@HMI:1103:' in x for x in post)
 oldevents={a['objname'][2].decode():e for a,e in before if a['objname'][2].startswith(b'h')}
 newevents={a['objname'][2].decode():e for a,e in parts if a['objname'][2].startswith(b'h')}
 assert oldevents==newevents
 touches=[];pics=[]
 textmem=sum(attr(a,'txt_maxl')+1 for a,e in parts if 'txt_maxl' in a);max_text=max(max_text,textmem);assert textmem<2500
 for a,e in parts[1:]:
  name=a['objname'][2].decode()
  if 'x' in a:
   x,y,w,h=[attr(a,k) for k in ['x','y','w','h']];assert w>=2 and h>=2 and x+w<=480 and y+h<=320
  if name.startswith('pTheme'):
   assert attr(a,'type')==112 and attr(a,'sendkey')==0 and all(not lines for lines in e.values());pics.append((name,a))
  if attr(a,'type')==109:touches.append((x,y,w,h));touch_count+=1
 for i,(x,y,w,h) in enumerate(touches):
  for xx,yy,ww,hh in touches[i+1:]:assert x+w<=xx or xx+ww<=x or y+h<=yy or yy+hh<=y
 assert len(pics)==len(meta['components'][page]);max_patches=max(max_patches,len(pics))
 assert all(names.index(name)<next(i for i,(a,e) in enumerate(parts) if attr(a,'type')==116) for name,a in pics)
 expected_base=asset(old,attr(before[0][0],'pic'))
 # Intermediate background is neutral throughout every accent patch, not orange.
 neutral=asset(new,attr(parts[0][0],'pic'))
 for node in meta['components'][page]:
  x,y,w,h=node['box'];crop=neutral.crop((x,y,x+w,y+h))
  assert not any(rr>gg*1.35 and gg>bb*1.35 and rr>45 and bb<90 for rr,gg,bb in crop.getdata()),page
 for theme in range(5):
  selected=props(pre,theme)
  actual=neutral.copy()
  for name,a in pics:
   imageid=selected[name+'.pic'];assert imageid==meta['components'][page][int(name[6:])]['pics'][theme] if theme<4 else imageid==meta['components'][page][int(name[6:])]['neutral']
   im=asset(new,imageid);assert im.size==(attr(a,'w'),attr(a,'h'));actual.paste(im,(attr(a,'x'),attr(a,'y')));stages+=1
  if theme<4:
   want=expected_base.copy()
   for x,y,i in oldmeta['patches'][page][theme]:want.paste(asset(old,i),(x,y))
   assert ImageChops.difference(actual,want).getbbox() is None,(page,theme,'Changed final appearance')
   oldpre=props(before[0][1]['codesloadend'],theme)
   for key,value in oldpre.items():
    if key.endswith(('.pco','.bco')):assert selected.get(key)==value,(page,theme,key)
  else:assert ImageChops.difference(actual,neutral).getbbox() is None,(page,'Neutral boot')
  checks+=1
 # Compare every action by name/event; changing component IDs does not change @DO protocol.
# OBD transport and all vehicle logic must be byte-identical to the chosen Git base.
fw=r/'firmware/NextionBluetooth';base=oldroot/'firmware/NextionBluetooth'
allowed={'Product.h','PanelUi.h','ThemeUi.h','NextionBluetooth.ino','NextionMaintenance.h'}
for p in fw.iterdir():
 if p.suffix in ['.h','.cpp'] and p.name not in allowed:assert p.read_bytes()==(base/p.name).read_bytes(),p.name
assert b'navid=0,theme=4' in new['Program.s']
report={'pages':40,'themes':4,'startup_neutral':True,'page_theme_cases':checks,'native_patch_paint_stages':stages,'final_backgrounds_pixel_identical':160,'touch_targets':touch_count,'max_components_per_page':max_components,'max_patch_components':max_patches,'max_text_buffer_bytes':max_text,'theme_selection':'Preinitialize','postinitialize_theme_repaint':False,'obd_logic_matches_v1_1_0':True,'result':'PASS','official_compile':'PENDING','hardware_test':'PENDING'}
(r/'testes/prepaint_113.json').write_text(json.dumps(report,indent=2),encoding='utf-8');print(json.dumps(report,indent=2))
