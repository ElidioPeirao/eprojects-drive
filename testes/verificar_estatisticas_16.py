from pathlib import Path
import sys,json,struct,csv
from PIL import Image,ImageDraw,ImageFont,ImageChops
r=Path(__file__).resolve().parent.parent
sys.path.insert(0,str(r/'ihm/projeto'))
from hmi_binario import read_hmi,read_page
items=read_hmi((r/'ihm/EPROJECTS_DRIVE_1_0_14.HMI').read_bytes())
layout=json.loads((r/'assets/layouts_1_0_14.json').read_text(encoding='utf-8'));glyphs=layout['glyphs'];assets={}
def rgb(n):return ((n>>11&31)<<3,(n>>5&63)<<2,(n&31)<<3)
bg=rgb(2178)
def asset(i):
 if i not in assets:
  raw=items[str(i)+'.i'];w,h=struct.unpack_from('<HH',raw,12);data=struct.unpack('<'+'H'*(w*h),raw[24:])
  im=Image.new('RGB',(h,w));im.putdata([rgb(n) for n in data]);assets[i]=im.transpose(Image.Transpose.ROTATE_90)
 return assets[i]
def decimal(im,x,y,g):
 w,h=g['dot'],g['h'];size=max(2,min(5,h//20));xx=(w-size)//2 if w>size else 0;yy=h*4//5
 if yy+size*2>=h:yy=h-size*2-1
 tx=max(0,xx-1);ty=yy+size*2;d=ImageDraw.Draw(im)
 d.rectangle((x,y,x+w-1,y+h-1),fill=bg);d.rectangle((x+xx,y+yy,x+xx+size-1,y+yy+size-1),fill=rgb(65535))
 d.line((x+xx+size-1,y+yy+size-1,x+tx,y+ty),fill=rgb(65535));d.line((x+xx+size-2,y+yy+size-1,x+tx,y+ty-1),fill=rgb(65535))
boxes=[(27,105,200,42),(253,105,200,42),(27,177,200,42),(253,177,200,42)]
def expected(value,box):
 x,y,w,h=box;im=Image.new('RGB',(480,320),bg)
 g=next(g for g in glyphs[6:] if sum(g['dot'] if c=='.' else g['w'] for c in value)<=w and g['h']<=h)
 width=sum(g['dot'] if c=='.' else g['w'] for c in value);x+=(w-width)//2;y+=(h-g['h'])//2
 for c in value:
  if c=='.':decimal(im,x,y,g)
  else:im.paste(asset(g['first']+'0123456789.-'.index(c)),(x,y))
  x+=g['dot'] if c=='.' else g['w']
 return im
frames=[]
for line in (r/'testes/indicator_commands_1_0_16.log').read_text(encoding='utf-8').splitlines():
 if line.startswith('FRAME '):
  _,id,label,reset=line.split();frame={'signal':int(id),'label':label,'reset':int(reset),'commands':[],'values':{}};frames.append(frame)
 elif line.startswith('EXPECT '):
  _,slot,value=line.split(' ',2);frame['values'][int(slot)]=value
 else:frame['commands'].append(line)
font=ImageFont.truetype('C:/Windows/Fonts/consola.ttf',16)
background_id=int.from_bytes(read_page(items['8.pa'])[1][0][0]['pic'][2],'little')
screen=asset(background_id).copy();checked=0;maxbytes=0;textchecks=0;repairs=0;examples=[]
for f in frames:
 if f['reset']:screen=asset(background_id).copy();visible={f'tV{i}':True for i in range(6)}
 if f['label']=='REPAIR':
  for x,y,w,h in boxes:ImageDraw.Draw(screen).rectangle((x,y,x+w-1,y+h-1),fill=bg)
  repairs+=1
 maxbytes=max(maxbytes,sum(len(c)+3 for c in f['commands']))
 assert maxbytes<2600
 for cmd in f['commands']:
  d=ImageDraw.Draw(screen)
  if cmd.startswith('vis '):
   name,v=cmd[4:].split(',');visible[name]=bool(int(v))
  elif cmd.startswith('xstr '):
   params=next(csv.reader([cmd[5:]]));a=list(map(int,params[:10]));value=params[10]
   x,y,w,h,fontid,pco,bco,xcen,ycen,sta=a
   assert 0<=x<x+w<=480 and 0<=y<y+h<=320
   assert fontid==0 and xcen==ycen==sta==1 and h>=16 and len(value)*8<=w,(value,w,h)
   d.rectangle((x,y,x+w-1,y+h-1),fill=rgb(bco))
   # Apenas a previa do texto usa fonte aproximada. Os numeros sao os bitmaps exatos da HMI.
   d.text((x+w/2,y+h/2),value,font=font,anchor='mm',fill=rgb(pco));textchecks+=1
  else:
   op,params=cmd.split(' ',1);a=list(map(int,params.split(',')))
   if op=='pic':
    im=asset(a[2]);assert 12<=a[0] and 44<=a[1] and a[0]+im.width<=468 and a[1]+im.height<=270
    screen.paste(im,(a[0],a[1]))
   elif op=='fill':
    assert 0<=a[0]<a[0]+a[2]<=480 and 0<=a[1]<a[1]+a[3]<=320
    d.rectangle((a[0],a[1],a[0]+a[2]-1,a[1]+a[3]-1),fill=rgb(a[4]))
   elif op=='draw':d.rectangle(tuple(a[:4]),outline=rgb(a[4]))
   elif op=='line':d.line(tuple(a[:4]),fill=rgb(a[4]))
   else:raise AssertionError(cmd)
 # Todos os valores nativos da pagina pai permanecem ocultos durante o popup.
 assert not any(visible.get(f'tV{i}',True) for i in range(6))
 for slot,value in f['values'].items():
  x,y,w,h=boxes[slot];crop=(x,y,x+w,y+h)
  assert ImageChops.difference(screen.crop(crop),expected(value,boxes[slot]).crop(crop)).getbbox() is None,(f['signal'],f['label'],slot,value)
  checked+=1
 if f['label']=='OPEN' and f['signal'] in (0,7):examples.append(screen.copy())
out=Image.new('RGB',(960,320));out.paste(examples[0],(0,0));out.paste(examples[1],(480,0));out.save(r/'assets/ESTATISTICAS_1_0_16_PREVIA.png')
result={'actual_popup_frames':len(frames),'numeric_boxes_pixel_exact':checked,'signals':30,'text_rectangles_checked':textchecks,'unchanged_popup_repairs':repairs,'max_popup_frame_bytes':maxbytes,'native_parent_values_hidden':True,'preview_text_font':'approximation; numbers use actual HMI resources','result':'PASS'}
(r/'testes/estatisticas_ui_1_0_16.json').write_text(json.dumps(result,indent=2),encoding='utf-8');print(json.dumps(result,indent=2))
