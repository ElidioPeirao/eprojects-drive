"""Nextion NX4832T035_011: lista Bluetooth real controlada pelo ESP32."""
from pathlib import Path
from collections import OrderedDict
import copy,struct,io,json,re,hashlib
from PIL import Image,ImageDraw,ImageFont
from hmi_binario import *
HERE=Path(__file__).resolve().parent;ROOT=HERE.parent;TOP=ROOT.parent
OUTPUT=ROOT/'EPROJECTS_BLUETOOTH_V1.HMI'
source=(HERE/'modelo_base.HMI').read_bytes();original=read_hmi(source)
header,parts=read_page(original['0.pa']);_,kb=read_page(original['4.pa']);_,bt=read_page(original['5.pa'])
MODELS={'Page':parts[0],'Hotspot':parts[1],'Button':bt[1],'Text':kb[1],'Timer':kb[17]}
PAGES=['bluetooth','config','parear'];EVENTS={};FIELDS={};ACTIONS={};ASSETS=[];BACKGROUND_MAP={}
ORANGE=(255,124,24);WHITE=(239,242,244);MUTED=(149,157,165);GREEN=(44,220,107);RED=(241,77,61);BG=(9,11,14)
def c565(c):return ((c[0]>>3)<<11)|((c[1]>>2)<<5)|(c[2]>>3)
class Canvas:
    def __init__(self):self.im=Image.new('RGB',(1920,1280),BG);self.d=ImageDraw.Draw(self.im)
    def text(self,x,y,t,n=12,color=WHITE,center=False):
        f=ImageFont.truetype('C:/Windows/Fonts/arialbd.ttf',n*4);bb=self.d.textbbox((0,0),t,font=f)
        self.d.text((x*4-(bb[2]-bb[0])/2 if center else x*4,y*4-bb[1]),t,font=f,fill=color)
    def rect(self,box,color=ORANGE,fill=BG,r=6):self.d.rounded_rectangle(tuple(v*4 for v in box),r*4,fill=fill,outline=color,width=4)
    def button(self,box,t,color=ORANGE):self.rect(box,color);self.text((box[0]+box[2])/2,(box[1]+box[3])/2-5,t,10,color,True)
    def line(self,points,c=ORANGE,w=2):self.d.line([(x*4,y*4) for x,y in points],fill=c,width=w*4,joint='curve')
    def image(self):return self.im.resize((480,320),Image.Resampling.LANCZOS)
def title(c,t):
    c.line([(17,8),(17,31),(29,21),(10,11),(10,29),(29,16),(17,8)],ORANGE,2)
    c.text(40,14,t,17);c.line([(8,39),(472,39)],(48,52,57),1)
def field(name,box,initial='',size=0,color=WHITE):return (name,box,initial,size,color)
c=Canvas();title(c,'BLUETOOTH');c.button((390,7,472,33),'CANCELAR',RED)
for i in range(4):c.rect((8,81+i*43,472,122+i*43),(49,54,62),r=4)
c.button((366,256,416,278),'SUBIR');c.button((422,256,472,278),'DESCER')
for x,t,col in [(8,'BUSCAR',ORANGE),(126,'CONECTAR',GREEN),(244,'DESCONECTAR',RED),(362,'AJUSTES',ORANGE)]:c.button((x,283,x+110,314),t,col)
ASSETS.append(c.image())
FIELDS['bluetooth']=[field('tMode',(210,13,174,21),'ESP32 DevKit',0,MUTED),
 field('tStatus',(12,43,456,21),'Aguardando ESP32...',0,ORANGE),field('tPeer',(12,65,456,16),'Sem conexao',0,MUTED),field('tCount',(12,258,348,20),'Toque BUSCAR',0,MUTED)]
for i in range(4):
    FIELDS['bluetooth'] += [field('tN'+str(i),(15,84+i*43,449,20),'---'),field('tM'+str(i),(15,105+i*43,449,16),'',0,MUTED)]
ACTIONS['bluetooth']=[(8,283,110,31,'hScan','SCAN'),(126,283,110,31,'hConnect','CONNECT'),(244,283,110,31,'hDisconnect','DISCONNECT'),(390,7,82,26,'hCancel','CANCEL'),(366,256,50,22,'hUp','UP'),(422,256,50,22,'hDown','DOWN')]
for i in range(4):ACTIONS['bluetooth'].append((8,81+i*43,464,41,'hRow'+str(i),'SELECT:'+str(i)))
ACTIONS['bluetooth'].append((362,283,110,31,'hConfig','page config'))
c=Canvas();title(c,'CONFIGURACAO');c.text(13,75,'TIPO DE BLUETOOTH',10,ORANGE)
c.button((10,93,234,132),'USAR CLASSICO / SPP');c.button((246,93,470,132),'USAR BLE / GATT')
c.text(13,145,'PIN / CODIGO DE PAREAMENTO',10,ORANGE)
for x,t in [(10,'1234'),(166,'0000'),(322,'123456')]:c.button((x,163,x+148,200),t)
c.button((10,232,234,269),'ALTERNAR SSP / PIN');c.button((246,232,470,269),'TESTAR OBD / ATI',GREEN)
c.button((10,282,470,314),'VOLTAR A LISTA')
ASSETS.append(c.image())
FIELDS['config']=[field('tCfg',(13,46,454,21),'Aguardando ESP32...',0,MUTED),field('tPin',(13,207,454,21),'PIN: 1234',0,MUTED),field('tInfo',(13,273,454,8),'',0,MUTED)]
# Campo informativo ocupa a faixa de estado superior; 8px nao comporta fonte 16.
FIELDS['config'][-1]=field('tInfo',(13,54,454,19),'Trocar modo reinicia o ESP32.',0,ORANGE)
FIELDS['config'][0]=field('tCfg',(240,14,230,20),'CLASSICO / SPP',0,MUTED)
ACTIONS['config']=[(10,93,224,39,'hClassic','MODE:0'),(246,93,224,39,'hBle','MODE:1'),(10,163,148,37,'hPin1','PIN:1234'),(166,163,148,37,'hPin0','PIN:0000'),(322,163,148,37,'hPin6','PIN:123456'),(10,232,224,37,'hSSP','SSP'),(246,232,224,37,'hTest','TEST'),(10,282,460,32,'hBack','page bluetooth')]
c=Canvas();c.rect((26,43,454,277),ORANGE,r=10);c.text(240,65,'PAREAMENTO BLUETOOTH',19,ORANGE,True)
c.text(240,108,'Confira o codigo antes de aceitar',12,WHITE,True)
c.button((46,223,230,260),'RECUSAR',RED);c.button((250,223,434,260),'ACEITAR',GREEN)
ASSETS.append(c.image())
FIELDS['parear']=[field('tPass',(95,137,290,53),'------',1),field('tPair',(43,192,394,23),'Aguardando confirmacao',0,MUTED)]
ACTIONS['parear']=[(46,223,184,37,'hNo','PAIR:0'),(250,223,184,37,'hYes','PAIR:1')]
def tx(s):return f'prints "@{s}",0\nprinth 0A'
def component(kind,name,cid,box=None,events=None,initial='',fontid=0,color=WHITE):
    attrs,ev=copy.deepcopy(MODELS[kind]);set_attr(attrs,'id',cid);set_attr(attrs,'objname',name)
    for k in ['sendkey','vscope']:
        if k in attrs:set_attr(attrs,k,0)
    if box:
        x,y,w,h=box;assert w>=2 and h>=2 and x+w<=480 and y+h<=320
        for k,v in dict(x=x,y=y,w=w,h=h,endx=x+w-1,endy=y+h-1).items():set_attr(attrs,k,v)
    if kind=='Hotspot':set_attr(attrs,'type',109);attrs.pop('pic',None)
    if kind=='Timer':set_attr(attrs,'tim',1000);set_attr(attrs,'en',1)
    if kind in ['Button','Text']:
        for k,v in dict(txt='',txt_maxl=64,font=fontid,sta=1,bco=c565(BG),pco=c565(color),borderw=0,style=0,xcen=0,ycen=1,isbr=0).items():
            if k in attrs:set_attr(attrs,k,v)
        for k in ['pic','picc','pic2','picc2']:
            if k in attrs:set_attr(attrs,k,65535)
        if name=='tPass':set_attr(attrs,'xcen',1)
    ev=OrderedDict((k,[]) for k in ev)
    for k,v in (events or {}).items():ev[k]=v.splitlines()
    return attrs,ev
def picture(im):
    raw=b''.join(struct.pack('<H',c565(p)) for p in im.transpose(Image.Transpose.ROTATE_270).get_flattened_data())
    h=bytearray(original['0.i'][:24]);struct.pack_into('<HHI',h,12,*im.size,len(raw))
    o=io.BytesIO();im.save(o,format='PNG');data=o.getvalue();p=bytearray(original['0.is'][:27]);struct.pack_into('<HHI',p,12,*im.size,len(data))
    return bytes(h)+raw,bytes(p)+data
def build():
    items=OrderedDict()
    for i,im in enumerate(ASSETS):items[f'{i}.i'],items[f'{i}.is']=picture(im)
    for new,old in [(0,2),(1,1),(2,0)]:items[f'{new}.zi']=original[f'{old}.zi']
    for pid,page in enumerate(PAGES):
        init='\n'.join(name+'.txt="'+text+'"' for name,box,text,font,col in FIELDS[page])+'\n'+tx('PAGE:'+str(pid))
        parts=[component('Page',page,0,events={'codesloadend':init})]
        for k,v in dict(sta=2,pic=BACKGROUND_MAP.get(page,pid),bco=c565(BG)).items():set_attr(parts[0][0],k,v)
        for name,box,initial,fontid,col in FIELDS[page]:parts.append(component('Text',name,len(parts),box,initial=initial,fontid=fontid,color=col))
        if page=='bluetooth':
            timer='hb++\nif(hb==6)\n{\ntStatus.txt="ESP32 sem resposta. Confira RX/TX e alimentacao."\n}'
            parts.append(component('Timer','tm0',len(parts),events={'codestimer':timer}))
        for x,y,w,h,name,code in ACTIONS[page]:
            parts.append(component('Hotspot',name,len(parts),(x,y,w,h),{'codesup':code if code.startswith('page ') else tx(code)}))
        items[f'{pid}.pa']=write_page(header,parts,page)
        EVENTS[page]={a['objname'][2].decode():ev for a,ev in parts}
        folder=HERE/'eventos'/page;folder.mkdir(parents=True,exist_ok=True)
        for name,ev in EVENTS[page].items():
            for event,lines in ev.items():
                if lines:(folder/f'{name}_{event}.txt').write_text('\n'.join(lines)+'\n',encoding='ascii')
    manifest=bytearray(original['main.HMI'][:96]);refs=[]
    oldrefs={original['main.HMI'][o+8:o+16].split(b'\0')[0].decode():original['main.HMI'][o:o+8] for o in range(96,len(original['main.HMI']),16)}
    for ext,names in [('i',[f'{i}.i' for i in range(len(ASSETS))]),('zi',['0.zi','1.zi','2.zi']),('pa',[f'{i}.pa' for i in range(len(PAGES))])]:
        for name in names:
            oldname=({'0.zi':'2.zi','1.zi':'1.zi','2.zi':'0.zi'}[name]) if ext=='zi' else '0.'+ext
            refs.append(oldrefs[oldname]+name.encode().ljust(8,b'\0'))
    struct.pack_into('<I',manifest,28,len(refs));items['main.HMI']=fix(manifest+b''.join(refs),'main')
    items['Program.s']=b'// EPROJECTS Bluetooth ESP32\r\nint sys0=0,sys1=0,sys2=0\r\nint hb=0\r\nbaud=9600\r\nbkcmd=0\r\npage bluetooth\r\n'
    OUTPUT.write_bytes(make_hmi(source,items));assert read_hmi(OUTPUT.read_bytes())==items
    for i,p in enumerate(PAGES):read_page(items[f'{i}.pa'])
    report=dict(arquivo=OUTPUT.name,bytes=OUTPUT.stat().st_size,sha256=hashlib.sha256(OUTPUT.read_bytes()).hexdigest(),paginas=PAGES,resolucao='480x320',crc='OK',compilacao_nextion='NAO EXECUTADA')
    (ROOT/'validacao.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
    for i,p in enumerate(PAGES):ASSETS[BACKGROUND_MAP.get(p,i)].save(TOP/'assets'/f'fundo_{p}.png')
    print(json.dumps(report,indent=2));return report
if __name__=='__main__':build()
