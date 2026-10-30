from pathlib import Path
import sys,json,struct,re
from PIL import Image,ImageDraw,ImageChops
r=Path(__file__).resolve().parent.parent
sys.path.insert(0,str(r/'ihm/projeto'))
from hmi_binario import read_hmi
items=read_hmi((r/'ihm/EPROJECTS_DRIVE_1_1_3.HMI').read_bytes())
layout=json.loads((r/'assets/layouts_1_1_3.json').read_text(encoding='utf-8'))
glyphs=layout['glyphs'];assets={}
def rgb(n):return ((n>>11&31)<<3,(n>>5&63)<<2,(n&31)<<3)
bg=rgb(4291)
THEME=int(sys.argv[1]) if len(sys.argv)>1 else 0
ACCENT=[64448,14047,2016,65535][THEME]
mapping=json.loads((r/"assets/theme_1_1_3.json").read_text())["mapping"][THEME]
def asset(i):
 if i not in assets:
  raw=items[str(i)+'.i'];w,h=struct.unpack_from('<HH',raw,12);data=struct.unpack('<'+'H'*(w*h),raw[24:])
  im=Image.new('RGB',(h,w));im.putdata([rgb(n) for n in data]);assets[i]=im.transpose(Image.Transpose.ROTATE_90)
 return assets[i]
def decimal(im,x,y,g):
 w,h=g['dot'],g['h'];size=max(2,min(5,h//20));xx=(w-size)//2 if w>size else 0;yy=h*4//5
 if yy+size*2>=h:yy=h-size*2-1
 tx=max(0,xx-1);ty=yy+size*2;d=ImageDraw.Draw(im)
 d.rectangle((x,y,x+w-1,y+h-1),fill=bg)
 d.rectangle((x+xx,y+yy,x+xx+size-1,y+yy+size-1),fill=rgb(ACCENT))
 d.line((x+xx+size-1,y+yy+size-1,x+tx,y+ty),fill=rgb(ACCENT))
 d.line((x+xx+size-2,y+yy+size-1,x+tx,y+ty-1),fill=rgb(ACCENT))
def expected(v,box,n):
 x,y,w,h=box;im=Image.new('RGB',(480,320),bg)
 first=0 if n==1 else 1 if n==2 else 2
 g=next(g for g in glyphs[first:] if sum(g['dot'] if c=='.' else g['w'] for c in v)<=w and g['h']<=h)
 width=sum(g['dot'] if c=='.' else g['w'] for c in v);x+=(w-width)//2;y+=(h-g['h'])//2
 for c in v:
  if c=='.':decimal(im,x,y,g)
  else:im.paste(asset(mapping[g['first']+'0123456789.-'.index(c)]),(x,y))
  x+=g['dot'] if c=='.' else g['w']
 return im
frames=[]
for line in (r/f'testes/panel_commands_113_tema{THEME}.log').read_text(encoding='utf-8').splitlines():
 if line.startswith('FRAME '):
  _,page,label,reset=line.split();current={'n':int(page)-2,'label':label,'reset':int(reset),'values':{},'commands':[]};frames.append(current)
 elif line.startswith('EXPECT '):
  _,slot,v=line.split(' ',2);current['values'][int(slot)]=v
 else:current['commands'].append(line)
screen=Image.new('RGB',(480,320),bg);visible={};native={};checked=0;repairs=0;shots=[];max_bytes=0
for f in frames:
 n=f['n'];boxes=layout['values'][str(n)]
 if f['reset']:
  screen=Image.new('RGB',(480,320),bg);visible={f'tV{i}':True for i in range(n)};native={f'tV{i}':'' for i in range(n)}
 if f['label']=='REPAIR':
  # Apaga toda a area: o reparo deve recuperar inclusive leitura constante.
  for x,y,w,h in boxes:ImageDraw.Draw(screen).rectangle((x,y,x+w-1,y+h-1),fill=bg)
  repairs+=n
 max_bytes=max(max_bytes,sum(len(c)+3 for c in f['commands']))
 for cmd in f['commands']:
  d=ImageDraw.Draw(screen)
  if cmd.startswith('vis '):
   name,v=cmd[4:].split(',');visible[name]=bool(int(v))
   if name.startswith('tV') and not int(v):
    x,y,w,h=boxes[int(name[2:])];d.rectangle((x,y,x+w-1,y+h-1),fill=bg)
  elif '.txt=' in cmd:
   name,val=cmd.split('.txt=',1);native[name]=val.strip('"')
  elif cmd.startswith(('pic ','fill ','line ')):
   op,params=cmd.split(' ',1);a=list(map(int,params.split(',')))
   if op=='pic':screen.paste(asset(a[2]),(a[0],a[1]))
   elif op=='fill':d.rectangle((a[0],a[1],a[0]+a[2]-1,a[1]+a[3]-1),fill=rgb(a[4]))
   else:d.line(tuple(a[:4]),fill=rgb(a[4]))
 # Simula refresh atrasado de cada componente de valor ainda visivel.
 for slot in range(n):
  name=f'tV{slot}'
  if visible.get(name,True):
   x,y,w,h=boxes[slot];ImageDraw.Draw(screen).rectangle((x,y,x+w-1,y+h-1),fill=bg)
 for slot,v in f['values'].items():
  if v=='SEM PID':assert visible[f'tV{slot}'] and native[f'tV{slot}']==v;continue
  assert not visible[f'tV{slot}'],(n,f['label'],slot,'componente nativo cobrindo numero')
  x,y,w,h=boxes[slot];crop=(x,y,x+w,y+h)
  actual=screen.crop(crop);want=expected(v,boxes[slot],n).crop(crop)
  assert ImageChops.difference(actual,want).getbbox() is None,(n,f['label'],slot,v)
  checked+=1
 if f['label']=='ENTER' and n in (1,2,6):shots.append((n,screen.copy()))
out=Image.new('RGB',(960,640),rgb(0));d=ImageDraw.Draw(out)
for i,(n,im) in enumerate(shots):
 x=(i%2)*480;y=(i//2)*320;out.paste(im,(x,y));d.text((x+16,y+12),f'{n} indicadores - desenho real C++',fill=(255,121,0))
out.save(r/f'assets/tema{THEME}/PAINEL_NUMEROS_VALIDADO_113.png')
result={'actual_cpp_frames':len(frames),'numeric_boxes_pixel_exact':checked,'unchanged_value_regions_repaired':repairs,'layouts':6,'native_refresh_simulated':True,'max_panel_frame_bytes':max_bytes,'result':'PASS'}
(r/f'testes/painel_pixel_113_tema{THEME}.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
print(json.dumps(result,indent=2))
