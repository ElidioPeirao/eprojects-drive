from pathlib import Path
import sys,json,struct
from PIL import Image,ImageDraw,ImageChops
r=Path(__file__).resolve().parent.parent
sys.path.insert(0,str(r/'ihm/projeto'))
from hmi_binario import read_hmi
items=read_hmi((r/'ihm/EPROJECTS_DRIVE_1_1_0.HMI').read_bytes())
layout=json.loads((r/'assets/layouts_1_1_0.json').read_text(encoding='utf8'))
glyphs=layout['glyphs'];box=(140,110,288,88)
def rgb(n):return ((n>>11&31)<<3,(n>>5&63)<<2,(n&31)<<3)
bg=rgb(4291)
THEME=int(sys.argv[1]) if len(sys.argv)>1 else 0
ACCENT=[64448,14047,2016,65535][THEME]
mapping=json.loads((r/'assets/theme_1_1_0.json').read_text(encoding='utf-8'))['mapping'][THEME]
assets={}
def asset(i):
 if i not in assets:
  raw=items[str(i)+'.i'];w,h=struct.unpack_from('<HH',raw,12);data=struct.unpack('<'+'H'*(w*h),raw[24:])
  im=Image.new('RGB',(h,w));im.putdata([rgb(n) for n in data]);assets[i]=im.transpose(Image.Transpose.ROTATE_90)
 return assets[i]
def expected(value):
 im=Image.new('RGB',(480,320),bg)
 if value=='---':g=glyphs[1];width=3*g['w']
 else:
  g=next(g for g in glyphs[1:] if sum(g['dot'] if c=='.' else g['w'] for c in value)<=288 and g['h']<=88)
  width=sum(g['dot'] if c=='.' else g['w'] for c in value)
 x=140+(288-width)//2;y=110+(88-g['h'])//2
 for c in value:
  if c!='.':im.paste(asset(mapping[g['first']+'0123456789.-'.index(c)]),(x,y))
  else:
   w,h=g['dot'],g['h'];size=max(2,min(5,h//20));xx=(w-size)//2 if w>size else 0;yy=h*4//5
   if yy+size*2>=h:yy=h-size*2-1
   tx=max(0,xx-1);ty=yy+size*2
   d=ImageDraw.Draw(im);d.rectangle((x,y,x+w-1,y+h-1),fill=bg)
   d.rectangle((x+xx,y+yy,x+xx+size-1,y+yy+size-1),fill=rgb(ACCENT))
   d.line((x+xx+size-1,y+yy+size-1,x+tx,y+ty),fill=rgb(ACCENT))
   d.line((x+xx+size-2,y+yy+size-1,x+tx,y+ty-1),fill=rgb(ACCENT))
  x+=g['dot'] if c=='.' else g['w']
 return im
frames=[];current=None
for line in (r/f'testes/race_clock_110_tema{THEME}.log').read_text(encoding='utf-8-sig').splitlines():
 if line.startswith('FRAME '):current=[line[6:],[]];frames.append(current)
 else:current[1].append(line)
screen=Image.new('RGB',(480,320),bg);shots=[];checks=0
for v,cmds in frames:
 if v=='0.01':ImageDraw.Draw(screen).rectangle((140,110,230,197),fill=bg) # simula zero apagado externamente
 for cmd in cmds:
  op,params=cmd.split(' ',1);a=list(map(int,params.split(',')));d=ImageDraw.Draw(screen)
  if op=='pic':
   im=asset(a[2]);assert a[0]>=140 and a[1]>=110 and a[0]+im.width<=428 and a[1]+im.height<=198
   screen.paste(im,(a[0],a[1]))
  elif op=='fill':d.rectangle((a[0],a[1],a[0]+a[2]-1,a[1]+a[3]-1),fill=rgb(a[4]))
  elif op=='line':d.line(tuple(a[:4]),fill=rgb(a[4]))
  else:raise AssertionError(cmd)
 crop=(140,110,428,198)
 assert ImageChops.difference(screen.crop(crop),expected(v).crop(crop)).getbbox() is None,v
 if v in ['0.00','0.01','0.99','1.00','9.99','10.00']:shots.append((v,screen.crop(crop).copy()))
 checks+=1
out=Image.new('RGB',(600,360),bg);d=ImageDraw.Draw(out)
for i,(label,im) in enumerate(shots[:6]):
 x=8+(i%2)*298;y=8+(i//2)*116;d.text((x,y),label.replace('.',','),fill=(255,121,0));out.paste(im,(x,y+20))
out.save(r/f'assets/tema{THEME}/RACING_ZERO_VALIDADO.png')
print(json.dumps({'actual_cpp_frames':checks,'pixel_exact':'PASS','lost_leading_zero_repaired':True,'native_clock_hidden':True}))
