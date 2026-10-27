from pathlib import Path
import csv,json
from PIL import Image,ImageDraw,ImageFont
r=Path(__file__).resolve().parent.parent
frames=[]
for line in (r/'testes/freeze_ui_actual_1_0_19.log').read_text(encoding='utf-8').splitlines():
 if line.startswith('FRAME '):frames.append({'page':int(line.split()[1]),'commands':[]})
 elif line.startswith(('tsw ','vis ','fill ','xstr ')):frames[-1]['commands'].append(line)
assert len(frames)==4
rgb=lambda n:((n>>11&31)<<3,(n>>5&63)<<2,(n&31)<<3)
font=ImageFont.truetype('C:/Windows/Fonts/consola.ttf',16);screens=[];checks=0;maxbytes=0
for frame in frames:
 screen=Image.new('RGB',(480,320),rgb(32));draw=ImageDraw.Draw(screen);boxes=[]
 maxbytes=max(maxbytes,sum(len(c)+3 for c in frame['commands']))
 for command in frame['commands']:
  if command.startswith('fill '):
   x,y,w,h,color=map(int,command[5:].split(','));assert x>=0 and y>=0 and x+w<=480 and y+h<=320;draw.rectangle((x,y,x+w-1,y+h-1),fill=rgb(color))
  elif command.startswith('xstr '):
   fields=next(csv.reader([command[5:]]));x,y,w,h,f,c,bg,xc,yc,sta=map(int,fields[:10]);text=fields[10]
   assert f==0 and xc==yc==sta==1 and 0<=x<x+w<=480 and 0<=y<y+h<=320
   assert font.getlength(text)<=w and h>=23,(text,w,h)
   for xx,yy,ww,hh in boxes:assert x+w<=xx or xx+ww<=x or y+h<=yy or yy+hh<=y,(text,(x,y,w,h),(xx,yy,ww,hh))
   boxes.append((x,y,w,h));checks+=1
   draw.rectangle((x,y,x+w-1,y+h-1),fill=rgb(bg));draw.text((x+w/2,y+h/2),text,font=font,anchor='mm',fill=rgb(c))
 assert len(boxes)==17 and maxbytes<3000
 screen.save(r/"assets"/f"FREEZE_FRAME_1_0_20_PAGINA_{frame['page']+1}.png");screens.append(screen)
out=Image.new('RGB',(960,640));
for i,screen in enumerate(screens):out.paste(screen,((i%2)*480,(i//2)*320))
out.save(r/'assets/FREEZE_FRAME_1_0_20_PREVIA.png')
result={'pages':len(frames),'text_rectangles_checked':checks,'no_overlap':True,'max_frame_bytes':maxbytes,'text_preview_font':'approximation of compiled font 0','result':'PASS'}
(r/'testes/freeze_visual_1_0_19.json').write_text(json.dumps(result,indent=2),encoding='utf-8');print(json.dumps(result,indent=2))
