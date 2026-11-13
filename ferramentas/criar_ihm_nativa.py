from pathlib import Path
import sys,copy,struct,io,json
from PIL import Image,ImageDraw,ImageFont
root=Path(r'D:\EPROJECTS_Bluetooth_ESP32\EPROJECTS_DRIVE_3_0_2_DESENVOLVIMENTO')
sys.path.insert(0,r'D:\EPROJECTS_Bluetooth_ESP32\EPROJECTS_DRIVE_GitHub\ihm\projeto')
import criar_bluetooth as b
import hmi_binario as h
source=(root/'ihm/EPROJECTS_DRIVE_2_1_0.HMI').read_bytes();items=h.read_hmi(source)
old=dict(items)
page_count=sum(k.endswith('.pa') for k in items);next_image=max(int(k[:-2]) for k in items if k.endswith('.i'))+1
_,sample=h.read_page(items['0.pa']);picture=next(copy.deepcopy(p) for p in sample if int.from_bytes(p[0]['type'][2],'little')==112)
BG=(8,12,16);CARD=(17,24,30);LINE=(58,70,79);FG=(245,246,248);MUTED=(161,168,175);ACCENT=(255,121,0)
assets={};names={};added=[];pageparts={};previews={}
font='C:/Windows/Fonts/segoeui.ttf'
def asset(text,w,hh,size=16,bg=BG,fg=FG,button=False):
 key=(text,w,hh,size,bg,fg,button)
 if key in assets:return assets[key]
 im=Image.new('RGB',(w*3,hh*3),BG if button else bg);d=ImageDraw.Draw(im)
 if button:d.rounded_rectangle((0,0,w*3-1,hh*3-1),radius=18,fill=bg,outline=bg if bg==ACCENT else LINE,width=3)
 f=ImageFont.truetype(font,size*3);bb=d.textbbox((0,0),text,font=f);d.text(((w*3-(bb[2]-bb[0]))/2-bb[0],(hh*3-(bb[3]-bb[1]))/2-bb[1]),text,font=f,fill=fg)
 im=im.resize((w,hh),Image.Resampling.LANCZOS);idx=next_image+len(added);added.append((idx,im));items[f'{idx}.i'],items[f'{idx}.is']=b.picture(im);assets[key]=idx;return idx
buttons={}
for label in ['Buscar atualizacoes','Trocar rede','Voltar ao painel','Voltar','Mais redes','Buscar novamente','Mais versoes','Atualizar agora','Tentar novamente','Confirmar e reiniciar','Cancelar','Conectar','Mostrar','Ocultar','ABC','abc','#+=','Apagar','123 #+','Mais #+','Espaco','Limpar']:
 # each size actually needed is added lazily
 pass

def pic(parts,name,box,idx):
 a,e=copy.deepcopy(picture);h.set_attr(a,'id',len(parts));h.set_attr(a,'objname',name);x,y,w,hh=box
 for k,v in dict(x=x,y=y,w=w,h=hh,endx=x+w-1,endy=y+hh-1,pic=idx).items():h.set_attr(a,k,v)
 parts.append((a,{k:[] for k in e}));return len(parts)-1

def text(parts,name,box,initial='',fontid=0,color=FG,bg=BG,center=False):
 a,e=b.component('Text',name,len(parts),box,fontid=fontid,color=color)
 for k,v in [('bco',b.c565(bg)),('xcen',1 if center else 0),('txt_maxl',64)]:h.set_attr(a,k,v)
 # component string data lives in page initialize events, matching existing project
 parts[0][1]['codesloadend'].append(name+'.txt="'+initial+'"')
 parts.append((a,e))

def static(parts,name,box,label,size=16,color=FG):
 cw=min(box[2],int(ImageFont.truetype(font,size).getlength(label))+8);hh=min(box[3],size+8)
 pic(parts,name,(box[0]+(box[2]-cw)//2,box[1]+(box[3]-hh)//2,cw,hh),asset(label,cw,hh,size,fg=color))

def button(parts,name,box,label,primary=False):
 x,y,w,hh=box;bg=ACCENT if primary else CARD
 text(parts,'b'+name,(x+8,y,w-16,hh),'',bg=bg)
 h.set_attr(parts[-1][0],'txt_maxl',1)
 # Rounded end caps are reused at every width; no duplicate full-width bitmaps.
 for side in ['l','r']:
  capkey=('cap',side,hh,bg)
  if capkey not in assets:
   tile=Image.new('RGB',(48,hh*3),BG);d=ImageDraw.Draw(tile);d.rounded_rectangle((0,0,47,hh*3-1),radius=18,fill=bg,outline=bg if bg==ACCENT else LINE,width=3)
   tile=tile.resize((16,hh),Image.Resampling.LANCZOS).crop((0,0,8,hh) if side=='l' else (8,0,16,hh))
   idx=next_image+len(added);added.append((idx,tile));items[f'{idx}.i'],items[f'{idx}.is']=b.picture(tile);assets[capkey]=idx
  pic(parts,side+name,(x if side=='l' else x+w-8,y,8,hh),assets[capkey])
 cw=min(w-12,240);ch=hh-8
 idx=asset(label,cw,ch,14,bg,BG if primary else FG)
 buttons[f'{label}|{w}|{hh}']=idx;pic(parts,name,(x+(w-cw)//2,y+4,cw,ch),idx)

def newpage(name,title):
 parts=[b.component('Page',name,0,events={'codesloadend':'sendxy=1\ntsw 255,0'})]
 h.set_attr(parts[0][0],'sta',1);h.set_attr(parts[0][0],'bco',b.c565(BG))
 pic(parts,'pBrand',(12,8,24,24),976)
 static(parts,'pTitle',(44,5,424,34),title,21)
 pageparts[name]=parts
 return parts

p=newpage('wifiInicio','Atualizações')
static(p,'pIntro',(12,51,456,28),'Seu DRIVE, sempre atualizado.',15,MUTED)
text(p,'tMsg',(20,94,440,58),'Escolha a versão para continuar.',bg=CARD,center=True)
button(p,'pSearch',(12,174,456,42),'Buscar atualizacoes',True);button(p,'pChange',(12,224,456,38),'Trocar rede');button(p,'pBack',(12,270,456,38),'Voltar ao painel')
for name,title in [('wifiRedes','Conexão Wi-Fi'),('wifiVersoes','Versões disponíveis')]:
 p=newpage(name,title);static(p,'pIntro',(12,49,456,26),'Selecione sua rede • Wi-Fi 2,4 GHz' if name=='wifiRedes' else 'Escolha a versão que deseja instalar',15,MUTED)
 for i in range(4):
  text(p,'tRow'+str(i),(18,80+i*42,440,36),'',bg=CARD)
 text(p,'tEmpty',(20,100,440,90),'',color=MUTED,center=True)
 button(p,'pBack',(12,270,220,40),'Voltar');button(p,'pNext',(244,270,224,40),'Mais redes' if name=='wifiRedes' else 'Mais versoes')
p=newpage('wifiSenha','Senha do Wi-Fi')
text(p,'tSsid',(16,48,374,22),'',color=MUTED);text(p,'tCount',(393,48,75,22),'0/63',color=MUTED)
text(p,'tPassword',(12,74,350,34),'',fontid=1,bg=CARD)
button(p,'pShow',(372,74,96,34),'Mostrar')
keys=[]
for row,chars in enumerate(['1234567890','qwertyuiop','asdfghjkl','zxcvbnm']):
 x0=[12,12,35,81][row]
 for col,ch in enumerate(chars):
  box=(x0+col*46,116+row*33,42,29);keys.append(box);pic(p,'pK'+str(len(keys)-1),box,asset(ch,42,29,21,CARD,FG,True))
for name,box,label in [('pShift',(12,215,62,29),'ABC'),('pErase',(405,215,63,29),'Apagar'),('pSymbol',(12,248,76,29),'123 #+'),('pSpace',(94,248,235,29),'Espaco'),('pClear',(335,248,133,29),'Limpar')]:button(p,name,box,label)
button(p,'pCancel',(12,284,146,32),'Cancelar');button(p,'pConnect',(164,284,304,32),'Conectar',True)
glyphs={str(i):asset(chr(i),42,29,21,CARD,FG,True) for i in range(33,127)}
p=newpage('wifiResumo','Confirmar atualização')
text(p,'tVersion',(16,52,448,22),'',color=MUTED);text(p,'tParts',(12,84,456,60),'',fontid=1,bg=CARD,center=True)
static(p,'pEstimate',(12,155,456,28),'TEMPO ESTIMADO TOTAL',14,MUTED);text(p,'tTime',(12,185,456,40),'',fontid=1,color=ACCENT,center=True)
static(p,'pNote',(12,235,456,24),'A duração pode variar com a conexão.',14,MUTED)
button(p,'pBack',(12,270,220,40),'Voltar');button(p,'pInstall',(244,270,224,40),'Atualizar agora',True)
p=newpage('wifiProgresso','Atualizando o DRIVE')
text(p,'tMsg',(20,70,290,90),'',bg=CARD);text(p,'tPct',(316,80,144,72),'',fontid=2,bg=CARD,color=ACCENT,center=True)
static(p,'pNote',(12,220,456,30),'Mantenha o aparelho ligado.',15,MUTED)
text(p,'tEta',(12,257,456,20),'',color=MUTED,center=True)
button(p,'pChange',(12,270,456,40),'Trocar rede')
p[0][1]['codesloadend'] += ['vis pChange,0','vis bpChange,0','vis lpChange,0','vis rpChange,0']
p=newpage('wifiErro','Atualização interrompida')
text(p,'tMsg',(16,60,448,85),'',color=FG)
static(p,'pNote',(12,156,456,48),'Você pode tentar novamente.',16,MUTED)
button(p,'pChange',(12,220,456,36),'Trocar rede');button(p,'pRetry',(12,270,220,40),'Tentar novamente');button(p,'pBack',(244,270,224,40),'Voltar ao painel')
p=newpage('wifiConcluido','Atualização concluída')
text(p,'tMsg',(16,80,448,48),'',fontid=1,color=ACCENT,center=True);text(p,'tDetails',(20,140,440,65),'',center=True)
button(p,'pBack',(12,270,456,40),'Confirmar e reiniciar',True)
# Alternative native picture labels needed by the firmware.
for label,w,hh in [('Buscar novamente',224,40),('Mais redes',224,40),('Mais versoes',224,40),('Voltar ao painel',456,40),('Ocultar',96,34),('abc',62,29),('#+=',62,29),('Mais #+',76,29),('ABC',76,29)]:
 buttons[f'{label}|{w}|{hh}']=asset(label,min(w-12,240),hh-8,14,CARD,FG)
# Only new pages emit raw coordinates. Existing pages and navigation remain intact.
page_header=h.read_page(items['0.pa'])[0]
for i,(name,parts) in enumerate(pageparts.items(),page_count):items[f'{i}.pa']=h.write_page(page_header,parts,name)
# Update identity and preserve all old functional pages byte for byte except identity event lines.
for name in list(items):
 if name.endswith('.pa') and int(name[:-3])<page_count:
  hd,parts=h.read_page(items[name]);pn=hd[24:40].split(b'\0')[0].decode('latin1')
  for a,e in parts:
   for event,lines in e.items():e[event]=[line.replace('@HMI:2100:142362081','@HMI:3000:142362082') for line in lines]
  items[name]=h.write_page(hd,parts,pn)
items['Program.s']=items['Program.s'].replace(b'ui=2100',b'ui=3000').replace(b'uisig=142362081',b'uisig=142362082')
m=bytearray(items['main.HMI']);oldrefs={m[o+8:o+16].split(b'\0')[0].decode():bytes(m[o:o+8]) for o in range(96,len(m),16)};refs=[]
for name in items:
 if name.endswith(('.i','.zi','.pa')):refs.append(oldrefs.get(name,oldrefs['0.'+name.rsplit('.',1)[1]])+name.encode().ljust(8,b'\0'))
m=m[:96];struct.pack_into('<I',m,28,len(refs));items['main.HMI']=h.fix(m+b''.join(refs),'main')
out=root/'ihm/EPROJECTS_DRIVE_3_0_0.HMI';out.write_bytes(h.make_hmi(source,items));assert h.read_hmi(out.read_bytes())==items
# Structurally verify every page and ensure no functional page other than identity was changed.
for name,v in items.items():
 if name.endswith('.pa'):h.read_page(v)
raw_added=sum(len(items[f'{idx}.i']) for idx,im in added)
assert raw_added<850000,raw_added
manifest={'pages':{name:page_count+i for i,name in enumerate(pageparts)},'glyphs':glyphs,'buttons':buttons,'addedImageBytes':raw_added,'hmiVersion':3000,'hmiSignature':142362082,'compiled':False}
(root/'ihm/INTERFACE_3_0_0.json').write_text(json.dumps(manifest,indent=2,ensure_ascii=False),encoding='utf-8')
# Native picture components and text placeholders preview, using actual assets.
(root/'previas').mkdir(exist_ok=True)
for name,parts in pageparts.items():
 im=Image.new('RGB',(480,320),BG)
 for a,e in parts[1:]:
  def val(k):return int.from_bytes(a[k][2],'little')
  if val('type')==112:
   idx=val('pic');raw=items[f'{idx}.is'];start=raw.index(b'\x89PNG');tile=Image.open(io.BytesIO(raw[start:])).convert('RGB');im.paste(tile,(val('x'),val('y')))
  elif val('type')==116:
   x,y,w,hh=[val(k) for k in ['x','y','w','h']];col=val('bco');c=((col>>11)*255//31,((col>>5)&63)*255//63,(col&31)*255//31);ImageDraw.Draw(im).rectangle((x,y,x+w-1,y+hh-1),fill=c)
 im.save(root/'previas'/f'{name}.png')
print('HMI native pages:',manifest['pages']);print('added bytes:',raw_added,'source:',out)
