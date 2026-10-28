"""EPROJECTS DRIVE 1.1.0: Central, perfis, viagens e painel por gesto."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import math,json
import criar_bluetooth as b

ROOT=b.TOP
b.OUTPUT=b.ROOT/'EPROJECTS_DRIVE_1_1_0.HMI'
b.PAGES[:]=['bluetooth','config','parear']+['painel'+str(i) for i in range(1,7)]+['sensores','monitor','menu','atualizar','diagnostico','falha','senha','racing','tempos','ajustes','concluido','sistema','perfis','nome','viagens','viagem','teste','alertas','alertcfg','avisos','aviso','aparencia','previa','ordem','economia','ecoconfig','manutencao','servico','servconfig','numero','veiculo']
b.FIELDS.clear();b.ACTIONS.clear();b.ASSETS.clear();b.BACKGROUND_MAP.clear()
BG=(8,12,16);CARD=(17,24,30);LINE=(58,70,79);ORANGE=(255,121,0);WHITE=(245,246,248);MUTED=(161,168,175);GREEN=(29,225,118);RED=(249,76,66);YELLOW=(255,213,35)
b.BG=BG;b.WHITE=WHITE;b.ORANGE=ORANGE;b.GREEN=GREEN;b.RED=RED;b.MUTED=MUTED
FONT='C:/Windows/Fonts/segoeui.ttf';BOLD='C:/Windows/Fonts/arialbd.ttf'
FIELDS_BG={};HIDDEN={};CENTER=set();CAPTIONS={};TEXT_META={}
class Canvas:
 def __init__(self):self.im=Image.new('RGB',(1920,1280),BG);self.d=ImageDraw.Draw(self.im)
 def line(self,points,col=LINE,width=1):self.d.line([(round(x*4),round(y*4)) for x,y in points],fill=col,width=max(1,round(width*4)),joint='curve')
 def rect(self,box,fill=CARD,outline=LINE,r=9,width=1):self.d.rounded_rectangle(tuple(round(v*4) for v in box),r*4,fill=fill,outline=outline,width=max(1,round(width*4)))
 def text(self,x,y,t,size=16,col=WHITE,center=False,bold=False):
  f=ImageFont.truetype(BOLD if bold else FONT,size*4);bb=self.d.textbbox((0,0),t,font=f)
  self.d.text((x*4-((bb[2]-bb[0])/2 if center else 0)-bb[0],y*4-bb[1]),t,font=f,fill=col)
 def icon(self,name,x,y,size=20,col=ORANGE):
  k=size/24
  def pts(p):return [(x+a*k,y+z*k) for a,z in p]
  def ln(p,w=2):self.line(pts(p),col,w*k)
  def rect(a,fill=None,r=2):self.rect(tuple([x+a[0]*k,y+a[1]*k,x+a[2]*k,y+a[3]*k]),fill,col,r*k,1.7*k)
  def ellipse(a,fill=None,w=2):self.d.ellipse(tuple(round(v*4) for v in [x+a[0]*k,y+a[1]*k,x+a[2]*k,y+a[3]*k]),outline=col,fill=fill,width=max(1,round(w*k*4)))
  if name=='flag':
   ln([(5,2),(2,22)])
   for row in range(3):
    for c in range(4):
     if (row+c)%2==0:
      self.d.polygon([(round(a*4),round(z*4)) for a,z in pts([(6+c*4-row,3+row*4),(10+c*4-row,3+row*4),(9+c*4-row,7+row*4),(5+c*4-row,7+row*4)])],fill=col)
  elif name=='bluetooth':ln([(6,5),(18,17),(12,22),(12,2),(18,7),(6,19)])
  elif name=='back':ln([(15,4),(7,12),(15,20)])
  elif name=='next':ln([(9,4),(17,12),(9,20)])
  elif name=='home':ln([(2,11),(12,3),(22,11)]);ln([(5,10),(5,21),(19,21),(19,10)]);rect((10,14,14,21),None,0)
  elif name=='gauge':
   ellipse((3,3,21,21));ln([(12,12),(18,6)]);ellipse((10,10,14,14),col)
  elif name=='engine':
   ln([(2,9),(5,9),(8,5),(15,5),(18,9),(22,9),(22,18),(17,18),(14,21),(7,21),(4,17),(2,17),(2,9)]);ln([(10,2),(16,2)]);ln([(13,2),(13,5)])
  elif name=='battery':
   rect((2,6,22,21),None,1);ln([(7,3),(7,6)]);ln([(17,3),(17,6)]);ln([(5,13),(10,13)]);ln([(16,10),(16,16)]);ln([(13,13),(19,13)])
  elif name=='temp':
   ln([(9,17),(9,4),(12,2),(15,4),(15,17)]);ellipse((7,14,17,24));ln([(12,6),(12,18)]);ln([(18,6),(22,6)]);ln([(18,10),(21,10)])
  elif name=='oil':ln([(2,10),(6,4),(13,8),(20,7),(15,17),(6,17),(6,10),(2,10)]);ln([(9,3),(14,3)]);ln([(12,3),(12,8)]);ellipse((20,17,23,21),col)
  elif name=='intake':ln([(3,7),(8,7),(12,3),(20,3)]);ln([(3,12),(10,12),(14,8),(22,8)]);ln([(3,17),(8,17),(12,21),(20,21)])
  elif name=='monitor':
   for i,h in enumerate([8,16,23]):rect((3+i*7,23-h,7+i*7,23),col,0)
  elif name=='list':
   for yy in [5,12,19]:ellipse((2,yy-1,4,yy+1),col,1);ln([(8,yy),(22,yy)])
  elif name=='link':ellipse((2,6,14,18));ellipse((10,6,22,18));ln([(8,12),(16,12)])
  elif name=='gear':
   ellipse((6,6,18,18));ellipse((10,10,14,14))
   for a in range(8):
    t=a*math.pi/4;ln([(12+7*math.cos(t),12+7*math.sin(t)),(12+11*math.cos(t),12+11*math.sin(t))],4)
  elif name=='lock':rect((5,10,19,22),None,2);ln([(8,10),(8,5),(10,2),(14,2),(16,5),(16,10)]);ln([(12,14),(12,18)])
  elif name=='upload':ln([(12,18),(12,2),(6,8)]);ln([(12,2),(18,8)]);ln([(3,14),(3,22),(21,22),(21,14)])
  elif name=='check':ln([(4,12),(10,18),(21,5)],3)
  elif name=='close':ln([(5,5),(19,19)]);ln([(19,5),(5,19)])
  elif name=='pause':rect((6,3,9,21),col,0);rect((15,3,18,21),col,0)
  elif name=='search':ellipse((3,2,16,15));ln([(15,14),(22,21)])
  elif name=='trash':rect((6,7,19,22),None,1);ln([(3,5),(22,5)]);ln([(9,2),(16,2)]);ln([(10,10),(10,19)]);ln([(15,10),(15,19)])
  elif name=='info':ellipse((2,2,22,22),col);self.text(x+12*k,y+4*k,'i',16*k,BG,True,True)
 def button(self,box,label,icon=None,primary=False,danger=False):
  fill=ORANGE if primary else ((49,18,20) if danger else CARD);col=BG if primary else RED if danger else WHITE
  self.rect(box,fill,ORANGE if primary else RED if danger else LINE,r=7)
  x1,y1,x2,y2=box;ww=x2-x1;hh=y2-y1
  if icon:self.icon(icon,x1+11,y1+(hh-20)/2,20,col)
  self.text((x1+x2)/2+(9 if icon else 0),y1+(hh-16)/2,label,15,col,True,bold=primary)
 def image(self):return self.im.resize((480,320),Image.Resampling.LANCZOS)

def background(page,c):
 b.BACKGROUND_MAP[page]=len(b.ASSETS);b.ASSETS.append(c.image())
def field(page,name,box,initial='',font=0,col=WHITE,bg=BG,center=False,hidden=False):
 box=(box[0],box[1],box[2],max(16,box[3]));b.FIELDS.setdefault(page,[]).append((name,box,initial,font,col));FIELDS_BG[page,name]=bg
 if center:CENTER.add((page,name))
 if hidden:HIDDEN.setdefault(page,[]).append(name)
def action(page,box,name,code):
 if code.startswith('page '):code='NAV:'+str(b.PAGES.index(code[5:]))
 x1,y1,x2,y2=box;b.ACTIONS.setdefault(page,[]).append((x1,y1,x2-x1,y2-y1,name,code))
def header(c,title=None,icon=None):
 c.icon('flag',9,7,24)
 c.line([(8,37),(65,37)],ORANGE,2)
 c.line([(8,37),(472,37)],LINE)
 if title:
  if icon:c.icon(icon,12,45,20,WHITE)
  c.text(40 if icon else 12,47,title,18,WHITE,bold=True)
def tx(s):
 if s.startswith(('PAGE:','HMI:')):return f'prints "@{s}",0\nprinth 0A'
 return 'prints "@DO:",0\nprints tAck.txt,0\nprints ":'+s+'",0\nprinth 0A'
b.tx=tx

def page_start(page,title=None,icon=None,caption=None):
 c=Canvas();header(c,title,icon);b.FIELDS[page]=[];b.ACTIONS[page]=[]
 field(page,'tConn',(322,10,148,20),'OBD desconectado',0,MUTED)
 field(page,'tAck',(1,1,10,18),'',0,MUTED,hidden=True)
 field(page,'tBanner',(40,10,145,20),'DRIVE',0,ORANGE)
 if page not in ['atualizar','senha','concluido','parear']:action(page,(5,3,187,35),'hBanner','UI:ALERTCENTER')
 if caption:CAPTIONS[page]=caption
 return c
def hidden_status(page,name='tStatus'):
 field(page,name,(10,18,290,18),'',0,MUTED,hidden=True)
def foot(page,c,items):
 # items: label, icon, code, primary, danger
 gap=6;n=len(items);width=(464-gap*(n-1))//n
 for i,(label,icon,code,primary,danger) in enumerate(items):
  x=8+i*(width+gap);box=(x,276,x+width,316)
  c.button(box,label,icon,primary,danger);action(page,box,'hFoot'+str(i),code)
def txt_asset(text,w,h,size=14,col=WHITE,bg=CARD,bold=False,align='center',icon=None):
 c=Canvas();c.im=Image.new('RGB',(w*4,h*4),bg);c.d=ImageDraw.Draw(c.im)
 if icon:c.icon(icon,w-23,(h-20)/2,20,ORANGE)
 c.text(w/2 if align=='center' else 1,(h-size)/2,text,size,col,align=='center',bold)
 im=c.im.resize((w,h),Image.Resampling.LANCZOS);idx=len(b.ASSETS);b.ASSETS.append(im);return idx
# 0 — Conexao
p='bluetooth';c=page_start(p,'Conectar OBD','bluetooth','01 — CONEXÃO')
for i in range(4):
 y=78+i*45;c.rect((10,y,470,y+40));c.d.ellipse((20*4,(y+12)*4,32*4,(y+24)*4),outline=MUTED,width=5)
 c.icon('next',447,y+11,18,MUTED)
 field(p,'tN'+str(i),(42,y+3,356,19),'---',0,WHITE,CARD)
 field(p,'tM'+str(i),(42,y+22,356,16),'',0,MUTED,CARD)
 action(p,(10,y,470,y+40),'hRow'+str(i),'SELECT:'+str(i))
field(p,'tPeer',(12,258,250,16),'Selecione seu adaptador',0,MUTED)
field(p,'tCount',(268,258,140,16),'0 encontrados',0,MUTED)
hidden_status(p)
# paginacao compacta fora da lista
for box,name,code,ico in [((414,255,438,275),'hUp','UP','back'),((444,255,468,275),'hDown','DOWN','next')]:
 c.icon(ico,box[0]+5,box[1]+3,14,MUTED);action(p,box,name,code)
items=[('Ajustes','gear','UI:SETTINGS',False,False),('','search','SCAN',False,False),('','link','CONNECT',True,False)]
foot(p,c,items);field(p,'tSearch',(203,286,94,20),'Buscar',0,WHITE,CARD,True)
field(p,'tConnect',(360,286,98,20),'Conectar',0,BG,ORANGE,True)
background(p,c)
# 1 — Config Bluetooth
p='config';c=page_start(p,'Bluetooth','bluetooth','16 — BLUETOOTH / AJUSTES')
for box,label,code in [((12,80,238,117),'BLE','CFG:MODE:1'),((244,80,470,117),'Clássico','CFG:MODE:0')]:
 c.button(box,label);action(p,box,'hBle' if label=='BLE' else 'hClassic',code)
field(p,'tBle',(14,88,222,20),'BLE',0,WHITE,CARD,True)
field(p,'tClassic',(246,88,222,20),'Classico',0,WHITE,CARD,True)
c.rect((12,126,470,199));c.text(24,136,'PIN de pareamento',13,MUTED)
for i,pin in enumerate(['1234','0000','123456']):
 x=22+i*148;box=(x,157,x+138,190);c.button(box,pin);action(p,box,'hPin'+str(i),'CFG:PIN:'+pin)
 field(p,'tPin'+str(i),(x+4,163,130,20),pin,0,WHITE,CARD,True)
c.text(22,219,'Confirmação SSP',14,WHITE);c.rect((392,210,456,236),CARD,LINE,r=12)
field(p,'tSSP',(396,213,56,20),'OFF',0,MUTED,CARD,True,hidden=True);action(p,(12,204,470,242),'hSSP','CFG:SSP')
field(p,'tInfo',(24,247,440,18),'Desconecte para alterar.',0,MUTED)
foot(p,c,[('Voltar','back','UI:SETTINGS',False,False),('Salvar',None,'CFG:SAVE',True,False)])
background(p,c)
# 2 — Parear
p='parear';c=page_start(p,'Confirmar conexão','bluetooth','17 — PAREAMENTO')
c.icon('bluetooth',178,92,24,ORANGE)
field(p,'tPair',(82,89,334,25),'Confira o codigo no aparelho',0,MUTED)
field(p,'tPass',(64,134,352,68),'------',1,WHITE,BG,True)
c.text(240,222,'Confira o código nos dois aparelhos',15,MUTED,True)
foot(p,c,[('Recusar',None,'PAIR:0',False,True),('Confirmar',None,'PAIR:1',True,False)])
background(p,c)
# 3..8 — paineis
boxes={1:[(8,48,464,217)],2:[(8,48,228,217),(244,48,228,217)],3:[(8,48,149,217),(165,48,149,217),(322,48,150,217)],
4:[(8,48,228,104),(244,48,228,104),(8,160,228,105),(244,160,228,105)],
5:[(8,48,149,104),(165,48,149,104),(322,48,150,104),(8,160,228,105),(244,160,228,105)],
6:[(8,48,149,104),(165,48,149,104),(322,48,150,104),(8,160,149,105),(165,160,149,105),(322,160,150,105)]}
value_boxes={};label_boxes={};unit_boxes={}
for n in range(1,7):
 p='painel'+str(n);c=page_start(p,caption=f'{n+2:02} — PAINEL / {n} INDICADORES')
 hidden_status(p)
 c.rect((37,7,186,33),BG,BG,r=0)
 field(p,'tPager',(227,10,38,20),'',0,MUTED,center=True)
 field(p,'tDX',(10,18,18,18),'',0,MUTED,hidden=True)
 field(p,'tDY',(30,18,18,18),'',0,MUTED,hidden=True)
 value_boxes[n]=[];label_boxes[n]=[];unit_boxes[n]=[]
 for i,(x,y,w,h) in enumerate(boxes[n]):
  c.rect((x,y,x+w,y+h))
  if n==1:lb=(x+10,y+23,w-20,20);vb=(x+10,y+65,w-20,104);ub=(x+10,y+h-27,w-20,22)
  elif n<=3:lb=(x+7,y+18,w-14,22);vb=(x+10,y+54,w-20,106 if n==2 else 98);ub=(x+7,y+167,w-14,28)
  else:lb=(x+7,y+5,w-14,19);vb=(x+10,y+26,w-20,49);ub=(x+7,y+h-25,w-14,22)
  label_boxes[n].append(lb);value_boxes[n].append(vb);unit_boxes[n].append(ub)
  field(p,'tLabel'+str(i),lb,'',0,MUTED,CARD,True)
  field(p,'tUnit'+str(i),ub,'',0,WHITE,CARD,True)
  field(p,'tV'+str(i),vb,'',1,WHITE,CARD,True)
 foot(p,c,[('Menu','home','page menu',False,False),('Perfis','list','UI:PROFILES',False,False),('Racing','flag','UI:RACING',False,False)])
 # Paginas adicionais continuam acessiveis para mais de seis selecoes.
 c.icon('back',199,12,16,MUTED);c.icon('next',272,12,16,MUTED)
 action(p,(193,6,223,34),'hPrev','UI:PREV');action(p,(265,6,295,34),'hNext','UI:NEXT')
 background(p,c)
# 9 — sensores
p='sensores';c=page_start(p,'Seu painel',caption='09 — ESCOLHER INDICADORES')
field(p,'tSelected',(250,47,150,20),'2 selecionados',0,MUTED)
field(p,'tSelPage',(410,47,60,20),'1 / 4',0,MUTED,center=True)
selector_boxes=[]
for i in range(8):
 x=12+(234 if i>=4 else 0);y=83+(i%4)*43
 c.rect((x,y,x+222,y+36));selector_boxes.append((x,y))
 field(p,'tOpt'+str(i),(x+39,y+8,174,22),'',0,WHITE,CARD)
 action(p,(x,y,x+222,y+36),'hOpt'+str(i),'SENS:TOGGLE:'+str(i))
field(p,'tHint',(12,257,456,17),'',0,MUTED)
foot(p,c,[('Voltar','back','SENS:BACK',False,False),('Próximos','next','SENS:NEXT',False,False),('Aplicar',None,'SENS:APPLY',True,False)])
background(p,c)
# 10 — monitor
p='monitor';c=page_start(p,'Monitor','monitor','14 — MONITOR SERIAL')
c.rect((12,78,468,260))
field(p,'tLog',(122,46,98,22),'AO VIVO',0,GREEN,center=True)
field(p,'tMetric',(230,48,238,19),'Leitura continua ativa',0,MUTED)
for i in range(8):field(p,'tL'+str(i),(20,85+i*21,440,20),'',0,WHITE,CARD)
foot(p,c,[('Voltar','back','UI:LOGRETURN',False,False),('',None,'LOG:PAUSE',False,False),('Limpar','trash','LOG:CLEAR',False,False)])
field(p,'tPause',(174,286,132,20),'Pausar visual',0,ORANGE,CARD,True)
background(p,c)

# 11 — Menu
p='menu';c=page_start(p,'Seu Drive','home','02 — MENU PRINCIPAL')
for i,(label,ico,code) in enumerate([('Painel','gauge','UI:PANEL'),('Racing','flag','UI:RACING'),('Economia','gauge','UI:ECONOMY'),('Manutenção','gear','UI:MAINTENANCE'),('Viagens','list','UI:TRIPS'),('Diagnóstico','engine','UI:DTC'),('Perfis','gauge','UI:PROFILES'),('Monitor','monitor','UI:MONITOR')]):
 x=12+(i%4)*116;y=80+(i//4)*94;c.rect((x,y,x+108,y+84))
 c.icon(ico,x+40,y+12,28,ORANGE);c.text(x+54,y+57,label,12,WHITE,True,bold=True)
 action(p,(x,y,x+108,y+84),'hMenu'+str(i),code)
hidden_status(p,'tMenuStatus')
foot(p,c,[('Conexão','link','page bluetooth',False,False),('Ajustes','gear','UI:SETTINGS',False,False)])
background(p,c)
# 12 — Atualizar
p='atualizar';c=page_start(p,'Atualizar IHM','upload','19 — ATUALIZAR IHM')
c.icon('upload',214,99,48,ORANGE)
field(p,'tUpdate',(24,154,432,23),'Pronto para receber a atualizacao',0,WHITE,center=True)
c.rect((40,189,392,204),CARD,LINE,r=4)
field(p,'tPct',(402,184,62,24),'0%',0,MUTED)
field(p,'tDetail',(20,220,440,23),'Mantenha o display ligado.',0,MUTED,center=True)
c.icon('info',18,250,18,MUTED);c.text(45,251,'Leitura pausada durante o envio',13,MUTED)
c.button((12,276,234,316),'Voltar','back');action(p,(12,276,234,316),'hBack','UPDATE:CANCEL')
c.button((246,276,468,316),'',primary=True);action(p,(246,276,468,316),'hStart','UPDATE:START')
field(p,'tAction',(254,287,206,20),'Preparar envio',0,BG,ORANGE,True)
background(p,c)
# 13 — DTC
p='diagnostico';c=page_start(p,'Diagnóstico','engine','12 — DIAGNÓSTICO')
field(p,'tMil',(212,46,256,23),'MIL: ---',0,ORANGE,center=True)
for i,label in enumerate(['Confirmados','Pendentes','Permanentes']):
 x=12+i*154;c.button((x,82,x+148,115),'');field(p,'tTab'+str(i),(x+3,91,142,18),label,0,WHITE,CARD,True)
 action(p,(x,82,x+148,115),['hStored','hPending','hPermanent'][i],'DTC:TAB:'+str(i))
for i in range(3):
 y=126+i*39;c.rect((12,y,468,y+34));c.icon('next',444,y+8,18,MUTED)
 field(p,'tCode'+str(i),(21,y+7,72,22),'---',0,WHITE,CARD)
 field(p,'tDesc'+str(i),(100,y+7,330,22),'',0,WHITE,CARD)
 field(p,'tEcu'+str(i),(14,y+2,30,12),'',0,MUTED,CARD,hidden=True)
 action(p,(12,y,468,y+34),'hCode'+str(i),'DTC:SELECT:'+str(i))
field(p,'tStatus',(12,246,322,21),'Somente leitura',0,MUTED)
field(p,'tPager',(378,246,56,21),'1 / 1',0,MUTED,center=True)
field(p,'tTotals',(14,48,180,18),'',0,MUTED,hidden=True)
action(p,(340,244,368,272),'hPrev','DTC:PREV');action(p,(424,244,468,272),'hNext','DTC:NEXT')
c.icon('back',345,249,17,MUTED);c.icon('next',444,249,17,MUTED)
c.button((12,276,234,316),'Voltar','back');action(p,(12,276,234,316),'hMenu','page menu')
c.button((246,276,468,316),'',primary=True);action(p,(246,276,468,316),'hRead','DTC:READ')
field(p,'tRun',(254,287,206,20),'Ler falhas',0,BG,ORANGE,True)
background(p,c)
# 14 — Falha
p='falha';c=page_start(p,'Detalhe da falha','engine','13 — DETALHE DA FALHA')
c.rect((12,82,468,224))
field(p,'tCode',(24,93,432,48),'---',1,WHITE,CARD)
field(p,'tDesc1',(24,151,432,25),'',0,WHITE,CARD)
field(p,'tDesc2',(24,179,432,25),'',0,WHITE,CARD)
field(p,'tOrigin',(24,204,432,18),'',0,MUTED,CARD)
c.icon('info',14,239,20,MUTED);c.text(44,241,'Consulte o diagnóstico do veículo',13,MUTED)
hidden_status(p)
foot(p,c,[('Voltar','back','UI:DTC',False,False),('Monitor','monitor','UI:MONITOR',False,False)])
background(p,c)
# 15 — Senha
p='senha';c=page_start(p,'Acesso protegido','lock','18 — SENHA DE ATUALIZAÇÃO')
c.rect((12,130,208,186))
field(p,'tKey',(24,140,172,38),'',1,WHITE,CARD,True)
field(p,'tAuth',(12,83,456,27),'Digite a senha para continuar.',0,MUTED)
keys=['1','2','3','4','5','6','7','8','9','<','0','C']
for i,key in enumerate(keys):
 x=232+(i%3)*80;y=116+(i//3)*38;c.button((x,y,x+74,y+32),key)
 action(p,(x,y,x+74,y+32),'hKey'+str(i),'AUTH:BACK' if key=='<' else 'AUTH:CLEAR' if key=='C' else 'AUTH:DIGIT:'+key)
foot(p,c,[('Cancelar',None,'AUTH:CANCEL',False,False),('Liberar',None,'AUTH:OK',True,False)])
background(p,c)
# 16 — Racing
p='racing';c=page_start(p,caption='10 — RACING')
for i,col in enumerate([GREEN,GREEN,YELLOW,(255,166,29),RED,RED]):
 x=36+i*44;c.d.ellipse(((x-13)*4,52*4,(x+13)*4,78*4),outline=col,fill=tuple(v//5 for v in col),width=5)
field(p,'tReady',(306,51,96,25),'NOT READY',0,RED,center=True)
field(p,'tSpeed',(401,51,69,25),'---',0,WHITE,center=True)
for box,label in [((12,90,124,158),'RPM'),((12,165,124,226),'BORBOLETA'),((132,90,468,226),'0 - 100 km/h')]:
 c.rect(box);c.text(399 if label=='0 - 100 km/h' else (box[0]+box[2])/2,box[1]+7,label,13,MUTED,True)
field(p,'tRate',(144,94,180,16),'Aguardando OBD',0,MUTED,CARD)
field(p,'tRpm',(20,118,96,33),'---',1,WHITE,CARD,True)
field(p,'tThrottle',(20,191,96,30),'---',0,WHITE,CARD,True)
field(p,'tClock',(140,110,288,88),'',1,WHITE,CARD,True,hidden=True)
c.text(443,167,'s',22,WHITE,True,bold=True)
field(p,'tBest',(142,202,154,22),'Melhor ---',0,WHITE,CARD)
field(p,'tLast',(306,202,154,22),'Ultimo ---',0,MUTED,CARD)
for i,label in enumerate(['0 - 60','100 - 200','1/4 milha']):
 x=12+i*154;c.rect((x,232,x+148,270));c.text(x+74,235,label,10,MUTED,True)
 field(p,['t060','t200','tQuarter'][i],(x+6,247,136,22),'---',0,WHITE,CARD,True)
hidden_status(p);field(p,'tLaunch',(20,35,20,14),'',0,WHITE,hidden=True);field(p,'tG',(42,35,20,14),'',0,WHITE,hidden=True)
foot(p,c,[('Histórico',None,'RACE:TIMES',False,False),('Rearmar',None,'RACE:REARM',False,False),('Zerar',None,'RACE:ZERO',False,False),('Monitor',None,'UI:MONITOR',False,False),('Sair',None,'RACE:EXIT',False,True)])
background(p,c)
# 17 — Tempos
p='tempos';c=page_start(p,'Seus tempos',caption='11 — TEMPOS SALVOS')
c.text(260,80,'Último',13,MUTED,True);c.text(407,80,'Melhor',13,MUTED,True)
labels=['0 - 60 km/h','0 - 100 km/h','100 - 200 km/h','1/8 milha *','1/4 milha *']
for i,label in enumerate(labels):
 y=102+i*29;c.line([(12,y+27),(468,y+27)],LINE);c.text(18,y+6,label,14,WHITE)
 field(p,'tLast'+str(i),(212,y+3,112,24),'---',0,WHITE,BG,True)
 field(p,'tBest'+str(i),(349,y+3,112,24),'---',0,YELLOW,BG,True)
 field(p,'tTrap'+str(i),(18,y+2,20,18),'',0,MUTED,hidden=True)
field(p,'tHistoryHint',(12,251,456,22),'Exclusao exige confirmacao.',0,MUTED)
hidden_status(p)
foot(p,c,[('Racing','flag','UI:RACING',False,False),('Menu','home','page menu',False,False),('',None,'RACE:CLEAR',False,True)])
field(p,'tClearHistory',(324,286,138,20),'Apagar historico',0,RED,(49,18,20),True)
background(p,c)

# 18 — Ajustes
p='ajustes';c=page_start(p,'Ajustes','gear','15 — AJUSTES')
for i,(label,ico,code) in enumerate([('Central do Sistema','info','UI:SYSTEM'),('Bluetooth','bluetooth','UI:BTCONFIG'),('Indicadores','gauge','UI:SENSORS'),('Alertas','info','UI:ALERTS'),('Aparência','gear','UI:APPEARANCE'),('Modo teste','gauge','UI:DEMO'),('Atualizar IHM','upload','UI:UPDATE'),('Leitura','list','OBD:TOGGLE')]):
 x=12+(234 if i%2 else 0);y=78+(i//2)*47;c.rect((x,y,x+222,y+41));c.icon(ico,x+10,y+10,20,ORANGE);c.text(x+39,y+14,label,14,WHITE)
 action(p,(x,y,x+222,y+41),'hSetting'+str(i),code)
field(p,'tRead',(376,229,78,20),'Pausada',0,MUTED,CARD,True)
field(p,'tInfo',(12,260,456,16),'',0,MUTED,hidden=True)
foot(p,c,[('Voltar','back','UI:SETTINGSBACK',False,False),('Manutenção',None,'UI:MAINTENANCE',False,False),('Economia',None,'UI:ECONOMY',False,False)])
background(p,c)
# 19 — Conclusao
p='concluido';c=page_start(p,'Tudo pronto',caption='20 — ATUALIZAÇÃO CONCLUÍDA')
c.d.ellipse((203*4,80*4,277*4,154*4),outline=GREEN,width=8);c.icon('check',219,97,42,GREEN)
field(p,'tUpdate',(16,178,448,30),'Atualizacao concluida',0,WHITE,center=True)
field(p,'tDetail',(16,215,448,25),'Confirme para reiniciar',0,MUTED,center=True)
c.button((12,276,468,316),'',primary=True);action(p,(12,276,468,316),'hStart','UPDATE:CONFIRM')
field(p,'tAction',(22,287,436,20),'Confirmar e reiniciar',0,BG,ORANGE,True)
field(p,'tPct',(12,251,456,18),'Reconexao automatica ao OBD',0,MUTED,center=True)
# Compatibilidade de nomes da rotina de manutencao.
action(p,(2,2,4,4),'hBack','UPDATE:CANCEL')
background(p,c)


# 20 — Central do Sistema
p='sistema';c=page_start(p,'Central do Sistema','info','21 — CENTRAL DO SISTEMA')
c.text(20,80,'EPROJECTS DRIVE',18,WHITE,bold=True)
field(p,'tVersion',(329,80,126,22),'1.1.0',0,ORANGE,center=True)
for i,label in enumerate(['Principal / IHM','Adaptador','Protocolo','Resposta OBD','Tempo ligado']):
 y=115+i*28;c.line([(16,y+26),(464,y+26)],LINE);c.text(19,y+6,label,12,MUTED)
 field(p,'tSys'+str(i),(149,y+3,312,23),'---',0,WHITE)
foot(p,c,[('Voltar','back','UI:SETTINGS',False,False),('Monitor','monitor','UI:MONITOR',False,False),('Atualizar','upload','UI:UPDATE',True,False)])
background(p,c)
# 21 — Perfis nomeados
p='perfis';c=page_start(p,'Perfis de painel','gauge','22 — PERFIS DE PAINEL')
field(p,'tProfilePage',(387,47,80,20),'1 / 2',0,MUTED,center=True)
for i in range(3):
 y=80+i*47;c.rect((12,y,468,y+41));c.icon('gauge',22,y+9,23,MUTED)
 field(p,'tP'+str(i),(58,y+3,274,22),'Vazio',0,WHITE,CARD)
 field(p,'tPM'+str(i),(58,y+23,274,17),'',0,MUTED,CARD)
 field(p,'tPF'+str(i),(335,y+10,120,22),'',0,ORANGE,CARD,True)
 action(p,(12,y,468,y+41),'hProfile'+str(i),'PROFILE:SELECT:'+str(i))
c.button((12,228,392,268),'',icon='list')
field(p,'tProfileHint',(58,238,326,22),'Escolher indicadores',0,WHITE,CARD)
action(p,(12,228,392,268),'hIndicators','UI:SENSORS')
for box,name,code,ico in [((401,232,431,265),'hPrev','PROFILE:PREV','back'),((438,232,468,265),'hNext','PROFILE:NEXT','next')]:
 c.icon(ico,box[0]+5,box[1]+7,20,MUTED);action(p,box,name,code)
foot(p,c,[('Voltar','back','page menu',False,False),('Novo',None,'PROFILE:NEW',True,False),('Usar',None,'PROFILE:USE',False,False),('Nome',None,'PROFILE:RENAME',False,False)])
background(p,c)
# 22 — Teclado alfanumerico (o nome e tratado/sanitizado pela unidade principal)
p='nome';c=page_start(p,'Nome',caption='23 — NOMEAR PAINEL / SERVIÇO')
c.rect((12,77,468,112));field(p,'tName',(21,79,438,31),'',1,WHITE,CARD)
rows=['1234567890','QWERTYUIOP','ASDFGHJKL','ZXCVBNM']
for ri,keys in enumerate(rows):
 width=42;gap=4;left=(480-(len(keys)*width+(len(keys)-1)*gap))//2;y=118+ri*29
 for ci,key in enumerate(keys):
  x=left+ci*(width+gap);box=(x,y,x+width,y+25);c.button(box,key)
  action(p,box,'hKey'+key,'PROFILE:CHAR:'+key)
c.button((256,238,359,268),'Espaço');action(p,(256,238,359,268),'hSpace','PROFILE:SPACE')
c.button((366,238,468,268),'Apagar');action(p,(366,238,468,268),'hErase','PROFILE:BACK')
field(p,'tNameHint',(12,244,236,22),'Ate 16 letras e numeros.',0,MUTED)
foot(p,c,[('Cancelar',None,'PROFILE:CANCEL',False,False),('Excluir',None,'PROFILE:DELETE',False,True),('Salvar',None,'PROFILE:SAVE',True,False)])
background(p,c)
# 23 — Viagem atual e historico
p='viagens';c=page_start(p,'Suas viagens','list','24 — HISTÓRICO DE VIAGEM')
c.rect((12,77,468,127));c.text(23,84,'VIAGEM ATUAL',10,MUTED)
field(p,'tTripCurrent',(23,100,433,24),'Aguardando velocidade OBD',0,WHITE,CARD)
action(p,(12,77,468,127),'hCurrent','TRIP:CURRENT')
for i in range(3):
 y=136+i*40;c.rect((12,y,468,y+35));c.icon('next',444,y+9,16,MUTED)
 field(p,'tTrip'+str(i),(22,y+6,410,23),'---',0,WHITE,CARD)
 action(p,(12,y,468,y+35),'hTrip'+str(i),'TRIP:SELECT:'+str(i))
field(p,'tTripHint',(12,258,456,17),'Distancia estimada por OBD.',0,MUTED)
foot(p,c,[('Voltar','back','page menu',False,False),('',None,'TRIP:TOGGLE',True,False),('Mais','next','TRIP:NEXT',False,False)])
field(p,'tTripAction',(180,286,120,20),'Salvar',0,BG,ORANGE,True)
background(p,c)
# 24 — Detalhe de viagem
p='viagem';c=page_start(p,'Resumo da viagem','list','25 — RESUMO DA VIAGEM')
field(p,'tTripTitle',(20,79,440,25),'---',0,ORANGE)
for i,label in enumerate(['Distancia / tempo','Media / maxima','RPM / temp. motor','Dados observados','Maior intervalo']):
 y=113+i*28;c.line([(16,y+26),(464,y+26)],LINE);c.text(19,y+6,label,12,MUTED)
 field(p,'tDetail'+str(i),(160,y+3,300,23),'---',0,WHITE)
foot(p,c,[('Viagens','back','UI:TRIPS',False,False),('Menu','home','page menu',False,False)])
background(p,c)


# 25 — Modo teste, disponivel sem conexao
p='teste';c=page_start(p,'Modo teste','gauge','26 — MODO TESTE')
c.rect((12,78,468,119),CARD,ORANGE);c.text(240,92,'SIMULAÇÃO SEM VEÍCULO',17,ORANGE,True,bold=True)
field(p,'tDemoState',(20,132,440,26),'Desativado',0,WHITE,center=True)
field(p,'tDemoNote',(20,168,440,42),'Valores ficticios. Nao grava viagens nem recordes.',0,MUTED,center=True)
field(p,'tDemoMetric',(20,211,440,20),'Nenhum comando sera enviado ao carro.',0,MUTED,center=True)
for i,(label,code) in enumerate([('Parado','DEMO:ZERO'),('Acelerar','DEMO:RUN'),('Ciclo auto','DEMO:AUTO')]):
 x=12+i*154;c.button((x,239,x+148,269),label);action(p,(x,239,x+148,269),'hScenario'+str(i),code)
foot(p,c,[('Voltar','back','UI:SETTINGS',False,False),('',None,'DEMO:TOGGLE',True,False),('Menu','home','NAV:11',False,False)])
field(p,'tDemoAction',(174,286,132,20),'Ativar teste',0,BG,ORANGE,True)
background(p,c)

# 26 — Configuracao de alertas por perfil
p='alertas';c=page_start(p,'Alertas','info','27 — CONFIGURAR ALERTAS')
field(p,'tOwner',(210,47,182,20),'Painel livre',0,MUTED)
field(p,'tPage',(410,47,60,20),'1 / 2',0,MUTED,center=True)
for i in range(4):
 y=79+i*46;c.rect((12,y,468,y+40));c.icon('next',442,y+12,16,MUTED)
 field(p,'tA'+str(i),(24,y+3,400,20),'---',0,WHITE,CARD)
 field(p,'tAS'+str(i),(24,y+23,400,16),'DESATIVADO',0,MUTED,CARD)
 action(p,(12,y,468,y+40),'hAlert'+str(i),'ALERT:EDIT:'+str(i))
foot(p,c,[('Voltar','back','UI:SETTINGS',False,False),('Ativos',None,'UI:ALERTCENTER',False,False),('Mais','next','ALERT:NEXT',False,False)])
background(p,c)
# 27 — Editar limite
p='alertcfg';c=page_start(p,caption='28 — EDITAR ALERTA')
field(p,'tTitle',(12,47,456,23),'TEMP MOTOR',0,ORANGE)
for y,label,name,initial,code in [(80,'Monitoramento','tEnabled','DESLIGADO','ALERT:ENABLE'),(120,'Nivel do aviso','tSeverity','ATENCAO','ALERT:LEVEL')]:
 c.rect((12,y,468,y+34));c.text(24,y+10,label,14,MUTED)
 field(p,name,(237,y+6,215,22),initial,0,WHITE,CARD,True)
 action(p,(12,y,468,y+34),'h'+name,code)
c.text(240,166,'LIMITE CONFIGURADO',12,MUTED,True)
c.rect((87,185,393,228));field(p,'tLimit',(93,191,294,30),'105 C',1,WHITE,CARD,True)
for box,label,step in [((12,185,80,228),'-10',-10),((400,185,468,228),'+10',10),((12,235,80,268),'-1',-1),((400,235,468,268),'+1',1)]:
 c.button(box,label);action(p,box,'hStep'+str(step).replace('-','M'),'ALERT:STEP:'+str(step))
field(p,'tHint',(87,235,306,33),'Limites iniciam desativados.',0,MUTED,center=True)
foot(p,c,[('Cancelar',None,'NAV:26',False,False),('Simular',None,'ALERT:SIMULATE',False,False),('Salvar',None,'ALERT:SAVE',True,False)])
background(p,c)
# 28 — Ativos / historico
p='avisos';c=page_start(p,'Central de alertas','info','29 — ATIVOS E HISTÓRICO')
c.button((12,77,310,107),'');field(p,'tTab',(22,84,278,20),'ATIVOS',0,ORANGE,CARD,True)
action(p,(12,77,310,107),'hTab','ALERT:TAB')
field(p,'tPage',(350,83,118,22),'1 / 1',0,MUTED,center=True)
for i in range(3):
 y=114+i*44;c.rect((12,y,468,y+39));c.icon('next',444,y+11,16,MUTED)
 field(p,'tA'+str(i),(24,y+3,408,19),'---',0,WHITE,CARD)
 field(p,'tAS'+str(i),(24,y+22,408,16),'',0,MUTED,CARD)
 action(p,(12,y,468,y+39),'hRow'+str(i),'ALERT:ROW:'+str(i))
field(p,'tInfo',(12,251,456,20),'Nenhum alerta.',0,MUTED)
foot(p,c,[('Voltar','back','ALERT:BACK',False,False),('Reconh. ativos',None,'ALERT:ACK',False,False),('Mais','next','ALERT:NEXT',False,False)])
background(p,c)
# 29 — Ocorrencia
p='aviso';c=page_start(p,'Detalhe do alerta','info','30 — DETALHE DO ALERTA')
field(p,'tTitle',(20,79,440,25),'---',0,ORANGE)
for i,label in enumerate(['Nivel / estado','Pico / limite','Inicio','Duracao','Situacao']):
 y=113+i*28;c.line([(16,y+26),(464,y+26)],LINE);c.text(19,y+6,label,12,MUTED)
 field(p,'tD'+str(i),(125,y+3,335,23),'---',0,WHITE)
foot(p,c,[('Voltar','back','NAV:28',False,False),('Reconhecer',None,'ALERT:ACK',True,False)])
background(p,c)
# 30 — Aparencia em rascunho
p='aparencia';c=page_start(p,'Aparência','gear','31 — PERSONALIZAÇÃO')
field(p,'tOwner',(231,47,239,20),'Painel livre',0,MUTED)
for i,label in enumerate(['Cor de destaque','Brilho dia','Brilho noite','Iluminacao','Visual','Troca de marcha']):
 y=78+i*27;c.rect((12,y,468,y+24));c.text(24,y+6,label,13,MUTED)
 field(p,'tS'+str(i),(250,y+3,152,19),'---',0,WHITE,CARD,True)
 if i in [1,2,5]:
  for box,txt,suffix in [((207,y,241,y+24),'-','-'),((421,y,468,y+24),'+','+')]:
   c.text((box[0]+box[2])/2,y+4,txt,17,WHITE,True)
   action(p,box,'hAdjust'+str(i)+('M' if suffix=='-' else 'P'),'STYLE:'+{1:'DAY',2:'NIGHT',5:'RPM'}[i]+':'+suffix)
 else:action(p,(12,y,468,y+24),'hStyle'+str(i),{0:'STYLE:COLOR',3:'STYLE:MODE',4:'STYLE:DENSITY'}[i])
c.button((12,243,468,269),'Ordem dos indicadores','list');action(p,(12,243,468,269),'hOrder','STYLE:ORDER')
foot(p,c,[('Cancelar',None,'STYLE:CANCEL',False,False),('Prévia',None,'STYLE:PREVIEW',False,False),('Salvar',None,'STYLE:SAVE',True,False)])
background(p,c)
# 31 — Previa isolada dos sensores e da conexao
p='previa';c=page_start(p,'Prévia da aparência','gauge','32 — PRÉVIA DA APARÊNCIA')
field(p,'tPreview',(12,78,456,20),'VALORES ILUSTRATIVOS',0,ORANGE,center=True)
for i,(x,label,unit) in enumerate([(12,'ROTACAO','rpm'),(244,'VELOCIDADE','km/h')]):
 c.rect((x,106,x+224,227));c.text(x+112,116,label,12,MUTED,True)
 field(p,'tP'+str(i),(x+9,140,206,53),'---',1,WHITE,CARD,True)
 field(p,'tU'+str(i),(x+9,198,206,22),unit,0,ORANGE,CARD,True)
field(p,'tPreviewNote',(12,237,456,24),'Leitura continua em segundo plano.',0,MUTED,center=True)
foot(p,c,[('Voltar','back','STYLE:BACK',False,False),('Restaurar',None,'STYLE:RESET',False,False),('Salvar',None,'STYLE:SAVE',True,False)])
background(p,c)
# 32 — Reordenacao explicita; o arraste continua reservado para paginas do painel
p='ordem';c=page_start(p,'Ordem dos indicadores','list','33 — ORDEM DOS INDICADORES')
field(p,'tPage',(389,47,80,20),'1 / 1',0,MUTED,center=True)
for i in range(6):
 y=79+i*27;c.rect((12,y,468,y+24));field(p,'tO'+str(i),(23,y+3,433,20),'---',0,WHITE,CARD)
 action(p,(12,y,468,y+24),'hOrder'+str(i),'STYLE:ROW:'+str(i))
c.text(240,249,'Selecione um item e use Antes ou Depois.',13,MUTED,True)
foot(p,c,[('Voltar','back','STYLE:BACK',False,False),('Antes',None,'STYLE:UP',False,False),('Depois',None,'STYLE:DOWN',False,False),('Mais','next','STYLE:PAGE',False,False)])
background(p,c)

# 33..39 — Economia/agenda. Seis paginas compartilham um unico fundo.
# Campos e botoes sao nativos: evita sete bitmaps completos adicionais na flash.
fleet_shared=None
fleet_page_titles=[
 ('economia','Economia e autonomia','34 — ECONOMIA E AUTONOMIA'),
 ('ecoconfig','Configurar economia','35 — AJUSTES DE ECONOMIA'),
 ('manutencao','Agenda de manutencao','36 — AGENDA DE MANUTENÇÃO'),
 ('servico','Detalhe do servico','37 — DETALHE DO SERVIÇO'),
 ('servconfig','Editar servico','38 — EDITAR SERVIÇO'),
 ('veiculo','Dados do veiculo','40 — DATA E ODOMETRO')
]
for p,title,caption in fleet_page_titles:
 c=page_start(p,caption=caption);c.icon('gauge',12,45,20,WHITE)
 field(p,'tFleetTitle',(40,47,422,23),title,0,ORANGE)
 for row in range(5):
  y=80+row*34;c.rect((12,y,468,y+30))
  field(p,'tFL'+str(row),(22,y+5,166,22),'',0,MUTED,CARD)
  field(p,'tFV'+str(row),(188,y+5,266,22),'---',0,WHITE,CARD)
  action(p,(12,y,468,y+30),'hFleetRow'+str(row),'FLEET:ROW:'+str(row))
 field(p,'tFleetNote',(12,252,456,20),'Configure os dados do seu veiculo.',0,MUTED)
 foot(p,c,[('',None,'FLEET:FOOT:0',False,False),('',None,'FLEET:FOOT:1',False,False),('',None,'FLEET:FOOT:2',True,False)])
 for i in range(3):
  x=14+i*156;field(p,'tFF'+str(i),(x,286,138,20),['Voltar','Configurar','Salvar'][i],0,BG if i==2 else WHITE,ORANGE if i==2 else CARD,True)
 if fleet_shared is None:fleet_shared=len(b.ASSETS);b.ASSETS.append(c.image())
 b.BACKGROUND_MAP[p]=fleet_shared
# Teclado numerico: reutiliza a geometria e o fundo existentes, com virgula em lugar de C.
p='numero';c=page_start(p,caption='39 — ENTRADA NUMÉRICA')
b.BACKGROUND_MAP[p]=b.BACKGROUND_MAP['senha']
field(p,'tNumTitle',(12,43,456,29),'Ajustar valor',0,WHITE)
field(p,'tNumHelp',(12,78,456,36),'Digite o valor e toque Salvar.',0,MUTED)
field(p,'tNumInput',(24,140,172,38),'',1,WHITE,CARD,True)
field(p,'tNumComma',(394,235,70,24),',',0,WHITE,CARD,True)
field(p,'tNumHint',(12,232,196,36),'',0,MUTED,center=True)
field(p,'tNumClear',(12,202,196,27),'Limpar',0,WHITE,CARD,True)
action(p,(12,202,208,229),'hNumClear','NUM:CLEAR')
keys=['1','2','3','4','5','6','7','8','9','<','0',',']
for i,key in enumerate(keys):
 x=232+(i%3)*80;y=116+(i//3)*38
 action(p,(x,y,x+74,y+32),'hNum'+str(i),'NUM:BACK' if key=='<' else 'NUM:KEY:'+key)
action(p,(8,276,237,316),'hNumCancel','NUM:CANCEL')
action(p,(243,276,472,316),'hNumSave','NUM:SAVE')
field(p,'tNumSubmit',(254,286,206,20),'Salvar',0,BG,ORANGE,True)

# Sprites numericos: desenho antialias em fundo identico ao cartao.
chars='0123456789.-';glyphs=[]
for size,w,h in [(112,68,104),(96,58,88),(82,49,88),(64,39,74),(50,30,60),(42,25,48),(34,21,40),(26,16,32),(20,13,26)]:
 first=len(b.ASSETS);dot=max(5,w//3);font=ImageFont.truetype(BOLD,size*4)
 for ch in chars:
  ww=dot if ch=='.' else w
  im=Image.new('RGB',(ww*4,h*4),CARD);d=ImageDraw.Draw(im)
  bb=d.textbbox((0,0),ch,font=font);ref=d.textbbox((0,0),'0',font=font)
  if ch=='.':
   # Separador decimal brasileiro: cache/string continuam com ponto; sprite mostra virgula.
   baseline=(h*4-(ref[3]-ref[1]))/2+(ref[3]-ref[1])
   cx=ww*2;rr=max(4,size*.16)
   cy=min(h*4-rr*3,baseline-rr)
   d.ellipse((cx-rr,cy-rr,cx+rr,cy+rr),fill=WHITE)
   d.line([(cx+rr*.5,cy+rr*.5),(cx-rr*.7,min(h*4-2,cy+rr*2.4))],fill=WHITE,width=max(3,round(rr)))
  else:
   d.text(((ww*4-bb[2]+bb[0])//2-bb[0],(h*4-ref[3]+ref[1])//2-ref[1]),ch,font=font,fill=WHITE)
  b.ASSETS.append(im.resize((ww,h),Image.Resampling.LANCZOS))
 glyphs.append(dict(size=size,w=w,h=h,dot=dot,first=first))
checkbox_first=len(b.ASSETS)
for checked in [False,True]:
 im=Image.new('RGB',(96,96),CARD);d=ImageDraw.Draw(im)
 d.rounded_rectangle((6,6,89,89),12,fill=ORANGE if checked else CARD,outline=ORANGE if checked else MUTED,width=4)
 if checked:d.line([(25,49),(41,65),(74,30)],fill=BG,width=10,joint='curve')
 b.ASSETS.append(im.resize((24,24),Image.Resampling.LANCZOS))
# Sprites de shift light: area 30x30, bordas e brilho suavizados.
light_first=len(b.ASSETS)
for on in [False,True]:
 for col in [GREEN,GREEN,YELLOW,(255,166,29),RED,RED]:
  im=Image.new('RGB',(120,120),BG);d=ImageDraw.Draw(im)
  if on:
   for radius,factor in [(58,.09),(55,.13),(51,.2)]:
    rgb=tuple(round(v*factor) for v in col);d.ellipse((60-radius,60-radius,60+radius,60+radius),fill=rgb)
  d.ellipse((12,12,108,108),fill=tuple(round(v*(.82 if on else .10)) for v in col),outline=col,width=5)
  if on:
   for rr,fac in [(34,.9),(25,1.)]:
    d.ellipse((57-rr,54-rr,57+rr,54+rr),fill=tuple(min(255,round(v*fac)) for v in col))
   d.ellipse((37,29,56,44),fill=tuple(min(255,round(v*.4+150)) for v in col))
  b.ASSETS.append(im.resize((30,30),Image.Resampling.LANCZOS))
# Etiquetas/Unidades dos 15 indicadores em todas as dimensoes de cartao.
labels=['ROTAÇÃO','VELOCIDADE','TEMP. MOTOR','TEMP. ÓLEO','ADMISSÃO','BORBOLETA','CARGA MOTOR','MAP ABSOLUTO','TENSÃO','FLUXO MAF','AVANÇO IGN.','COMBUSTÍVEL','TEMPO MOTOR','PRESS. COMB.','TEMP. EXTERNA','TURBO','PRESS. RAIL','STFT B1','LTFT B1','BORBOLETA B','PEDAL D','PEDAL E','EGR COMAND.','ERRO EGR','PURGA EVAP','CATALIS. B1','CATALIS. B2','CONSUMO HOR.','PRESS. ATM.','DIST. MIL']
units=['RPM','km/h','°C','°C','°C','%','%','bar abs','V','g/s','°','%','s','bar','°C','bar','bar','%','%','%','%','%','%','%','%','°C','°C','L/h','bar abs','km']
icons={2:'temp',3:'oil',4:'intake',8:'battery',14:'temp'}
label_pics={};unit_pics={};asset_cache={}
for n in range(1,7):
 label_pics[n]=[];unit_pics[n]=[]
 for slot in range(n):
  lx,ly,lw,lh=label_boxes[n][slot];ux,uy,uw,uh=unit_boxes[n][slot]
  lp=[];up=[]
  for i in range(30):
   key=('l',i,lw,lh)
   if key not in asset_cache:asset_cache[key]=txt_asset(labels[i],lw,lh,11 if lw<160 else 13,MUTED)
   lp.append(asset_cache[key]);key=('u',i,uw,uh)
   if key not in asset_cache:asset_cache[key]=txt_asset(units[i],uw,uh,16 if n<=3 else 14,WHITE,bold=True,icon=icons.get(i) if uw>130 else None)
   up.append(asset_cache[key])
  label_pics[n].append(lp);unit_pics[n].append(up)


select_labels=['Rotação','Velocidade','Temp. motor','Temp. óleo','Admissão','Borboleta','Carga','Pressão MAP','Tensão','Fluxo MAF','Avanço ign.','Combustível','Tempo motor','Press. comb.','Temp. externa','Turbo','Pressao rail','STFT B1','LTFT B1','Borboleta B','Pedal D','Pedal E','EGR comandada','Erro EGR','Purga EVAP','Catalisador B1','Catalisador B2','Consumo L/h','Pressao atm.','Distancia MIL']


toggle_first=len(b.ASSETS)
for on in [False,True]:
 c=Canvas();c.im=Image.new('RGB',(256,104),BG);c.d=ImageDraw.Draw(c.im)
 c.rect((0,1,64,25),ORANGE if on else LINE,ORANGE if on else LINE,r=12)
 c.d.ellipse(((41 if on else 3)*4,4*4,(61 if on else 23)*4,23*4),fill=WHITE)
 b.ASSETS.append(c.im.resize((64,26),Image.Resampling.LANCZOS))
arc_positions=[];arc_off=[];arc_on=[]
for k in range(32):
 a=math.radians(205+k*130/31);xx=round(240+210*math.cos(a));yy=round(194+129*math.sin(a))
 x=xx-4;y=yy-2;arc_positions.append((x,y))
 for on in [False,True]:
  im=Image.new('RGB',(36,60),CARD);d=ImageDraw.Draw(im)
  d.line((4*4,2*4,5*4,12*4),fill=ORANGE if on else LINE,width=5*4)
  (arc_on if on else arc_off).append(len(b.ASSETS));b.ASSETS.append(im.resize((9,15),Image.Resampling.LANCZOS))

header_first=len(b.ASSETS)
for mode in range(4):
 c=Canvas();c.im=Image.new('RGB',(80,80),BG);c.d=ImageDraw.Draw(c.im)
 col=[MUTED,GREEN,ORANGE,MUTED][mode]
 if mode==1:
  c.rect((1,1,19,19),GREEN,GREEN,r=4);c.icon('bluetooth',4,3,13,BG)
 elif mode==0:c.d.ellipse((4*4,4*4,16*4,16*4),outline=MUTED,width=4)
 elif mode==2:c.icon('pause',1,1,18,col)
 else:c.icon('bluetooth',1,1,18,col)
 b.ASSETS.append(c.im.resize((20,20),Image.Resampling.LANCZOS))

from modern_theme import prepare_themes
theme=prepare_themes(b,globals())
import hashlib
signature=hashlib.sha256()
for im in b.ASSETS:signature.update(im.tobytes())
signature.update(json.dumps([b.PAGES,b.FIELDS,b.ACTIONS],sort_keys=True,ensure_ascii=True).encode())
ui_signature=int.from_bytes(signature.digest()[:4],'little')&0x7fffffff

old_component=b.component;current_page=''
def component(kind,name,cid,box=None,events=None,initial='',fontid=0,color=WHITE):
 global current_page
 if kind=='Page':current_page=name
 attrs,ev=old_component(kind,name,cid,box,events,initial,fontid,color)
 for lines in ev.values():
  for i,line in enumerate(lines):lines[i]=line.replace('ESP32','Sistema')
 if kind=='Page':
  # Remove o anuncio antigo sem token; READY e sempre o ultimo passo do carregamento.
  lines=ev['codesloadend'];clean=[];i=0
  while i<len(lines):
   if lines[i].startswith('prints "@PAGE:'):i+=2;continue
   clean.append(lines[i]);i+=1
  ev['codesloadend']=clean+theme['events'][name]+['hb=0','sendxy='+('1' if name.startswith('painel') else '0')]+tx('HMI:1100:'+str(ui_signature)).splitlines()
  for fieldname in HIDDEN.get(name,[]):ev['codesloadend'].append('vis '+fieldname+',0')
  ev['codesloadend']+=['covx navid,tAck.txt,0,0','prints "@READY:'+str(b.PAGES.index(name))+':",0','prints tAck.txt,0','printh 0A']
 elif kind=='Text':
  if 'bco' in attrs:b.set_attr(attrs,'bco',b.c565(FIELDS_BG.get((current_page,name),BG)))
  if 'xcen' in attrs:b.set_attr(attrs,'xcen',1 if (current_page,name) in CENTER else 0)
  if 'txt_maxl' in attrs:b.set_attr(attrs,'txt_maxl',64 if name in ['tStatus','tInfo','tDetail','tAuth','tHint','tAS0','tAS1','tAS2','tAS3','tD1','tD2','tD3','tD4','tFleetNote','tNumHelp','tNumHint'] or name.startswith('tL') else 40)
 return attrs,ev
b.component=component
old_write=b.write_page
def write_page(header,parts,name):
 if name.startswith('painel'):
  drag='if(tch0>0&&tch0<480&&tch1>39&&tch1<270)\n{\ncovx tch0,tDX.txt,0,0\ncovx tch1,tDY.txt,0,0\nprints "@DO:",0\nprints tAck.txt,0\nprints ":TOUCH:",0\nprints tDX.txt,0\nprints ":",0\nprints tDY.txt,0\nprinth 0A\n}'
  parts.append(component('Timer','tmDrag',len(parts),events={'codestimer':drag}))
  b.set_attr(parts[-1][0],'tim',50)
 if name not in ['bluetooth','parear']:
  target='tAuth' if name=='senha' else 'tUpdate' if name in ['atualizar','concluido'] else 'tInfo' if name in ['config','ajustes'] else 'tLog' if name=='monitor' else 'tHint' if name=='sensores' else 'tMenuStatus' if name=='menu' else 'tConn' if name in b.PAGES[20:] else 'tStatus'
  parts.append(component('Timer','tm0',len(parts),events={'codestimer':f'hb++\nif(hb==6)\n{{\n{target}.txt="Sistema sem resposta"\n}}'}))
 return old_write(header,parts,name)
b.write_page=write_page
# Program com numero de versao consultavel durante a conclusao de upload.
old_build=b.build
def build():
 result=old_build()
 items=b.read_hmi(b.OUTPUT.read_bytes())
 items['Program.s']=b'// EPROJECTS DRIVE 1.1.0\r\nint sys0=0,sys1=0,sys2=0\r\nint hb=0,ui=1100,navid=0,theme=0\r\nbaud=115200\r\nbkcmd=0\r\npage bluetooth\r\n'
 b.OUTPUT.write_bytes(b.make_hmi(b.source,items));assert b.read_hmi(b.OUTPUT.read_bytes())==items
 result['bytes']=b.OUTPUT.stat().st_size
 import hashlib
 result['sha256']=hashlib.sha256(b.OUTPUT.read_bytes()).hexdigest()
 (b.ROOT/'validacao.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
 return result
b.build=build
# Contrato geometrico ESP32 <-> HMI.
header_code='#pragma once\n#include <stdint.h>\nstruct UiBox {uint16_t x,y,w,h;};\nstruct DigitSet {uint16_t first,w,h,dot;};\n'
header_code+=f'static const uint32_t UI_SIGNATURE={ui_signature}UL;\n'
header_code+=f'static const uint16_t UI_BG={b.c565(BG)},UI_CARD={b.c565(CARD)};\n'
header_code+='static const DigitSet DIGITS[]={\n'+''.join(' {%d,%d,%d,%d},\n'%(g['first'],g['w'],g['h'],g['dot']) for g in glyphs)+'};\n'
header_code+=f'static const uint16_t UI_ACCENT={b.c565(ORANGE)},UI_LINE={b.c565(LINE)};\n'
header_code+='static const unsigned DIGIT_COUNT=sizeof(DIGITS)/sizeof(DIGITS[0]);\n'
for name,arr in [('VALUE_BOXES',value_boxes),('LABEL_BOXES',label_boxes),('UNIT_BOXES',unit_boxes)]:
 header_code+=f'static const UiBox {name}[6][6]={{\n'
 for n in range(1,7):header_code+=' {'+','.join('{%d,%d,%d,%d}'%v for v in arr[n])+', {0,0,0,0}'*(6-n)+'},\n'
 header_code+='};\n'
for name,arr in [('LABEL_PICS',label_pics),('UNIT_PICS',unit_pics)]:
 header_code+=f'static const uint16_t {name}[6][6][30]={{\n'
 for n in range(1,7):header_code+=' {'+','.join('{'+','.join(str(x) for x in ids)+'}' for ids in arr[n])+',{0}'*(6-n)+'},\n'
 header_code+='};\n'
header_code+='static const UiBox CHECK_BOXES[8]={'+','.join('{%d,%d,24,24}'%(x+7,y+6) for x,y in selector_boxes)+'};\n'
header_code+=f'static const uint16_t CHECK_OFF={checkbox_first},CHECK_ON={checkbox_first+1},LIGHT_FIRST={light_first};\n'
header_code+='static const UiBox RACE_CLOCK_BOX={140,110,288,88};\n'
header_code+=f'static const uint16_t HEADER_FIRST={header_first};\n'


header_code+='static const UiBox OPTION_BOXES[8]={'+','.join('{%d,%d,174,22}'%(x+39,y+8) for x,y in selector_boxes)+'};\n'
header_code+=f'static const uint16_t TOGGLE_FIRST={toggle_first};\n'
header_code+='static const uint16_t ARC_POS[32][2]={'+','.join('{%d,%d}'%p for p in arc_positions)+'};\n'
header_code+='static const uint16_t ARC_OFF[32]={'+','.join(map(str,arc_off))+'};\n'
header_code+='static const uint16_t ARC_ON[32]={'+','.join(map(str,arc_on))+'};\n'
header_code+='static const unsigned UI_RESOURCE_COUNT='+str(len(b.ASSETS))+';\n'
header_code+='static const uint16_t ASSET_SIZE[][2]={'+','.join('{%d,%d}'%im.size for im in b.ASSETS)+'};\n'
(ROOT/'firmware/NextionBluetooth/ThemeUi.h').write_text(theme['header'],encoding='ascii')
(ROOT/'firmware/NextionBluetooth/PanelUi.h').write_text(header_code,encoding='ascii')
(ROOT/'assets/layouts_1_1_0.json').write_text(json.dumps(dict(cards=boxes,values=value_boxes,labels=label_boxes,units=unit_boxes,glyphs=glyphs,light_first=light_first,checkbox=checkbox_first,captions=CAPTIONS),ensure_ascii=False,indent=2),encoding='utf-8')
if __name__=='__main__':b.build()
