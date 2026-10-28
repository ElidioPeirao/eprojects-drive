from pathlib import Path
import sys,json,math
from PIL import Image,ImageDraw,ImageFont,ImageChops
ROOT=Path(__file__).resolve().parent.parent
sys.path.insert(0,str(ROOT/'ihm/projeto'))
import criar_drive_1_1_0 as v
b=v.b
THEME=int(sys.argv[1]) if len(sys.argv)>1 else 0
THEME_COL=[v.ORANGE,(49,219,255),(0,255,0),(255,255,255)][THEME]
OUTDIR=ROOT/"assets"/("tema"+str(THEME));OUTDIR.mkdir(exist_ok=True)
def native(im,page,name,text):
 entry=next(f for f in b.FIELDS[page] if f[0]==name)
 _,(x,y,w,h),_,font,col=entry
 if name in v.HIDDEN.get(page,[]):return
 bg=v.FIELDS_BG[page,name]
 if col==v.ORANGE:col=THEME_COL
 if bg==v.ORANGE:bg=THEME_COL
 if page in ['racing','tempos'] and name not in ['tConn']:text=text.replace('.',',')
 if name=='tConn':
  col=v.GREEN if text=='OBD conectado' else v.ORANGE if text in ['Manutencao','MODO TESTE'] else v.MUTED
 if name=='tReady':col=v.GREEN if text=='READY' else v.RED
 if name=='tRead':col=v.GREEN if text=='Ativa' else v.MUTED
 if name=='tBanner' and text.startswith(('!','REVISAO')):col=v.RED
 if name.startswith('tFV'):
  if text=='VENCIDO':col=v.RED
  elif text=='PROXIMO':col=v.YELLOW
  elif text in ['EM DIA','ATIVA']:col=v.GREEN
 if page=='config' and name in ['tBle','tPin0']:bg=THEME_COL;col=v.BG
 if page=='diagnostico' and name=='tTab0':bg=THEME_COL;col=v.BG
 layer=Image.new('RGB',(w*4,h*4),bg);d=ImageDraw.Draw(layer)
 f=ImageFont.truetype(v.BOLD if font else v.FONT,(30 if font else 15)*4);bb=d.textbbox((0,0),text,font=f)
 lines=[text]
 if font==0 and h>=32 and bb[2]-bb[0]>w*4:
  lines=['']
  for word in text.split():
   candidate=(lines[-1]+' '+word).strip()
   if d.textbbox((0,0),candidate,font=f)[2]>w*4 and lines[-1]:lines.append(word)
   else:lines[-1]=candidate
 height=len(lines)*17*4
 for i,line in enumerate(lines):
  lb=d.textbbox((0,0),line,font=f)
  xx=(w*4-(lb[2]-lb[0]))//2-lb[0] if (page,name) in v.CENTER else -lb[0]
  yy=(h*4-height)//2+i*17*4-lb[1]
  d.text((xx,yy),line,font=f,fill=col)
 im.paste(layer.resize((w,h),Image.Resampling.LANCZOS),(x,y))
def glyph(im,x,y,g,ch):
 if ch!='.':im.paste(b.ASSETS[v.theme['mapping'][THEME][g['first']+'0123456789.-'.index(ch)]],(x,y));return
 w,h=g['dot'],g['h'];size=max(2,min(5,h//20));xx=(w-size)//2 if w>size else 0;yy=h*4//5
 if yy+size*2>=h:yy=h-size*2-1
 tx=max(0,xx-1);ty=yy+size*2
 d=ImageDraw.Draw(im);d.rectangle((x,y,x+w-1,y+h-1),fill=v.CARD)
 d.rectangle((x+xx,y+yy,x+xx+size-1,y+yy+size-1),fill=THEME_COL)
 d.line((x+xx+size-1,y+yy+size-1,x+tx,y+ty),fill=THEME_COL)
 d.line((x+xx+size-2,y+yy+size-1,x+tx,y+ty-1),fill=THEME_COL)
def number(im,box,text,first=0):
 x,y,w,h=box
 for g in v.glyphs[first:]:
  width=sum(g['dot'] if c=='.' else g['w'] for c in text)
  if width<=w and g['h']<=h:
   xx=x+(w-width)//2;yy=y+(h-g['h'])//2
   for ch in text:
    glyph(im,xx,yy,g,ch);xx+=g['dot'] if ch=='.' else g['w']
   return
 raise AssertionError((box,text))
values={
'bluetooth':dict(tConn='OBD desconectado',tN0='USCAN PRO',tM0='BLE / -62 dBm',tN1='OBDLink MX+',tM1='BLE / -78 dBm',tN2='Vgate iCar Pro',tM2='BLE / -85 dBm',tN3='---',tM3='',tPeer='Selecione seu adaptador',tCount='3 / pagina 1',tSearch='Buscar',tConnect='Conectar'),
'config':dict(tConn='OBD desconectado',tInfo='Desconecte para alterar.',tBle='BLE',tClassic='Classico',tPin0='1234',tPin1='0000',tPin2='123456'),
'parear':dict(tConn='Pareando',tPair='USCAN PRO',tPass='482196'),
'sensores':dict(tSelected='4 selecionados',tSelPage='1 / 4'),
'monitor':dict(tLog='AO VIVO',tMetric='Leitura continua ativa',tL0='17:42:10 TX   010D',tL1='17:42:10 RX   41 0D 44',tL2='17:42:10 TX   010C',tL3='17:42:10 RX   41 0C 38 90',tL4='17:42:11 OBD  Conectado',tL5='17:42:11 RACE Leitura continua ativa',tPause='Pausar visual'),
'diagnostico':dict(tMil='Luz de injecao: ligada',tTab0='Confirmados',tTab1='Pendentes',tTab2='Permanentes',tCode0='P0300',tDesc0='Falhas de combustao',tCode1='P0133',tDesc1='Resposta lenta da sonda',tCode2='P0420',tDesc2='Eficiencia do catalisador',tStatus='Somente leitura',tPager='1/1',tRun='Ler falhas'),
'falha':dict(tCode='P0133',tDesc1='Resposta lenta da sonda',tDesc2='de oxigenio',tOrigin='ECU 7E8 / Motor'),
'senha':dict(tKey='****',tAuth='Digite a senha para continuar.'),
'racing':dict(tReady='READY',tSpeed='0 km/h',tRpm='6000',tThrottle='0%',tBest='Melhor 9.40 s',tLast='Ultimo 9.40 s',t060='3.20 s',t200='7.90 s',tQuarter='11.90 s'),
'tempos':{**{f'tLast{i}':s for i,s in enumerate(['3.20 s','6.80 s','7.90 s','7.80 s','11.90 s'])},**{f'tBest{i}':s for i,s in enumerate(['3.00 s','6.50 s','7.60 s','7.50 s','11.50 s'])}},
'ajustes':dict(tRead='Ativa'),
'atualizar':dict(tConn='Manutencao',tUpdate='Pronto para receber a atualizacao',tPct='0%',tDetail='Mantenha o display ligado.',tAction='Preparar envio'),
'concluido':dict(tConn='Aguardando reinicio',tUpdate='Atualizacao concluida',tDetail='Confirme para reiniciar',tAction='Confirmar e reiniciar',tPct='Reconexao automatica ao OBD')}
values.update({
'sistema':dict(tVersion='1.1.0',tSys0='1.1.0 / 1.1.0',tSys1='USCAN PRO',tSys2='CAN 11b / 500k',tSys3='67 ms / 0 falhas',tSys4='1:24:16'),
'perfis':dict(tProfilePage='1 / 2',tP0='DIARIO',tPM0='6 indicadores',tPF0='EM USO',tP1='RACING',tPM1='12 indicadores',tPF1='',tP2='VIAGEM',tPM2='4 indicadores',tPF2='',tProfileHint='Escolher indicadores'),
'nome':dict(tName='MODO RACING',tNameHint='Ate 16 letras e numeros.'),
'viagens':dict(tTripCurrent='12,80 km / 0:24:16',tTrip0='#18   42,50 km / 0:56:08',tTrip1='#17   18,20 km / 0:31:42',tTrip2='#16   7,30 km / 0:13:05',tTripAction='Salvar',tTripHint='Pagina 1 / 7 - distancia OBD estimada'),
'teste':dict(tConn='MODO TESTE',tDemoState='ATIVO / CONEXAO SIMULADA',tDemoNote='Nao grava viagens nem recordes ficticios.',tDemoMetric='Velocidade simulada: 68 km/h',tDemoAction='Desativar'),
'viagem':dict(tTripTitle='VIAGEM #18',tDetail0='42,50 km / 0:56:08',tDetail1='45,4 / 92 km/h',tDetail2='5100 / 94 C',tDetail3='2380 amostras / 0:48:31 em movimento',tDetail4='180 ms')})
values.update({
'alertas':dict(tOwner='DIARIO',tPage='1 / 2',tA0='TEMP MOTOR',tAS0='ATENCAO / 105 C',tA1='TEMP OLEO',tAS1='DESATIVADO',tA2='TURBO',tAS2='CRITICO / 1,50 bar',tA3='TENSAO BAIXA',tAS3='ATENCAO / 11,50 V'),
'alertcfg':dict(tTitle='TURBO',tEnabled='LIGADO',tSeverity='CRITICO',tLimit='1,50 bar',tHint='SIMULADO / ajuste em passos de 0,05 bar.',tConn='MODO TESTE'),
'avisos':dict(tTab='ATIVOS',tPage='1 / 1',tA0='TURBO / CRITICO',tAS0='1,80 bar / 8s / ATIVO',tA1='TEMP MOTOR',tAS1='108 C / 5s / RECONHECIDO',tA2='---',tAS2='',tInfo='MODO TESTE / historico separado',tBanner='! TURBO +1',tConn='MODO TESTE'),
'aviso':dict(tTitle='TURBO',tD0='Critico / ATIVO',tD1='1,80 bar / limite 1,50 bar',tD2='Sessao 18 / 0:12:24',tD3='0:00:08',tD4='Aguardando reconhecimento.',tBanner='! TURBO',tConn='MODO TESTE'),
'aparencia':dict(tOwner='DIARIO',tS0='LARANJA',tS1='90%',tS2='30%',tS3='DIA',tS4='SIMPLIFICADO',tS5='6500 rpm'),
'previa':dict(tPreview='PREVIA / VALORES ILUSTRATIVOS',tP0='3620',tP1='68',tU0='rpm',tU1='km/h',tPreviewNote='SIMPLIFICADO / unidades sem icones'),
'ordem':dict(tPage='1 / 2',tO0='1. ROTACAO',tO1='2. VELOCIDADE',tO2='3. TURBO RELATIVO',tO3='4. TEMP. MOTOR',tO4='5. TEMP. OLEO',tO5='6. TENSAO ECU')
})
def fleet_example(title,labels,vals,foot,note):
 out=dict(tFleetTitle=title,tFleetNote=note,tConn='MODO TESTE')
 for i in range(5):out['tFL'+str(i)]=labels[i];out['tFV'+str(i)]=vals[i]
 for i in range(3):out['tFF'+str(i)]=foot[i]
 return out
values.update({
'economia':fleet_example('Economia e autonomia',['Instantaneo','Media','Volume observado','Custo por km','Autonomia estim.'],['10,00 km/L','10,00 km/L','1,250 L','R$ 0,5990/km','~390 km / 39,0 L'],['Menu','Configurar','Manutencao'],'MODO TESTE: dados/configuracoes temporarios.'),
'ecoconfig':fleet_example('Configurar economia',['Tanque','Preco por litro','Unidade','Media referencia','Coleta OBD'],['60,0 L','R$ 5,99','km/L','10,00 km/L','ATIVA'],['Cancelar','Zerar media','Salvar'],'Toque nos campos. Salvar confirma os ajustes.'),
'manutencao':fleet_example('Agenda / pagina 1 de 2',['Odometro estim.','OLEO MOTOR','FILTRO OLEO','FILTRO AR','FILTRO COMBUST'],['~12345 km','VENCIDO','PROXIMO','DESATIVADO','DESATIVADO'],['Voltar','Veiculo','Mais'],'MODO TESTE: dados/configuracoes temporarios.'),
'servico':fleet_example('OLEO MOTOR',['Ultima revisao km','Ultima data','Proxima km','Proxima data','Situacao'],['10000 km','25/10/2025','20000 km','25/10/2026','VENCIDO'],['Voltar','Editar','Registrar'],'Toque REGISTRAR outra vez para confirmar.'),
'servconfig':fleet_example('Editar servico',['Nome','Ultimo km','Intervalo km','Ultima data','Intervalo meses'],['OLEO MOTOR','10000','10000 km','25/10/2025','12 meses'],['Cancelar','Desativar','Salvar'],'Intervalos conforme o manual do seu veiculo.'),
'veiculo':fleet_example('Dados do veiculo',['Data atual','Odometro','Aviso antes / km','Aviso antes / dia','Contagem parcial'],['25/10/2026 / conferir','12345 km / conferir','500 km','30 dias','OBD observado'],['Voltar','Confirmar','Economia'],'Confirme os dados do carro nesta partida.'),
'numero':dict(tConn='MODO TESTE',tNumTitle='Capacidade do tanque (L)',tNumHelp='Litros. Exemplo: 60,0. Zero = nao informado.',tNumInput='60,0',tNumComma=',',tNumHint='',tNumClear='Limpar',tNumSubmit='Salvar')
})
values['manutencao']['tBanner']='REVISAO: 2'
values['racing']['tRate']='67 ms / 14,9 Hz'
values['tempos']['tHistoryHint']='Distancias OBD. Exclusao exige confirmacao.'
samples={0:'3620',1:'68',2:'92',3:'102',4:'38',8:'14.1'}
selections={1:[0],2:[0,1],3:[0,1,2],4:[0,1,2,8],5:[0,1,2,4,8],6:[0,1,2,3,4,8]}
images={}
for page in b.PAGES:
 im=b.ASSETS[b.BACKGROUND_MAP[page]].copy()
 for x,y,idx in v.theme['patches'][page][THEME]:im.paste(b.ASSETS[idx],(x,y))
 fields=values.get(page,{}).copy()
 if page.startswith('painel'):fields['tBanner']='DIARIO'
 d=ImageDraw.Draw(im)
 if page=='config':
  d.rectangle((13,81,236,115),fill=THEME_COL);d.rectangle((23,158,157,188),fill=THEME_COL)
 if page=='diagnostico':d.rectangle((13,83,159,113),fill=THEME_COL)
 if page=='bluetooth':
  d.rounded_rectangle((10,78,469,117),radius=6,outline=THEME_COL,width=1)
  d.ellipse((21,91,31,101),fill=THEME_COL)
 state=0 if page in ['bluetooth','config'] else 3 if page=='parear' else 2 if page in ['atualizar','concluido','teste','alertcfg','avisos','aviso','economia','ecoconfig','manutencao','servico','servconfig','numero','veiculo'] else 1
 im.paste(b.ASSETS[v.header_first+state],(299,10))

 for name,box,initial,font,col in b.FIELDS[page]:
  native(im,page,name,fields.get(name,'OBD conectado' if name=='tConn' else initial))
 if page.startswith('painel'):
  ImageDraw.Draw(im).rectangle((190,6,294,33),fill=v.BG)
  n=int(page[-1])
  for slot,idx in enumerate(selections[n]):
   native(im,page,'tLabel'+str(slot),v.labels[idx])
   native(im,page,'tUnit'+str(slot),v.units[idx])
   number(im,v.value_boxes[n][slot],samples[idx],0 if n==1 else 1 if n==2 else 2)
 elif page=='racing':
  number(im,(140,110,288,88),'9.40',1)
  for i in range(6):im.paste(b.ASSETS[v.light_first+6+i],(21+i*44,50))
 elif page=='sensores':
  order=[0,1,2,3,4,8,6,5]
  for row,idx in enumerate(order):
   x,y=v.selector_boxes[row];native(im,page,'tOpt'+str(row),json.loads((ROOT/'signals.json').read_text(encoding='utf8'))[idx]['label'])
   im.paste(b.ASSETS[v.checkbox_first+(1 if idx in [0,1,2,8] else 0)],(x+7,y+6))
 elif page=='config':im.paste(b.ASSETS[v.toggle_first+1],(392,210))
 if page in ['aparencia','previa']:
  for name in (['tS0','tS3','tS4','tS5'] if page=='aparencia' else ['tPreview','tU0','tU1']):
   entry=next(f for f in b.FIELDS[page] if f[0]==name)
   x,y,w,h=entry[1]
   # Previa da cor azul nos controles nativos, sem alterar icones/fundos.
   color=v.ORANGE
   mask=Image.new('RGB',(w,h),v.FIELDS_BG[page,name]);md=ImageDraw.Draw(mask)
   font=ImageFont.truetype(v.FONT,15);txt=values[page][name];bb=md.textbbox((0,0),txt,font=font)
   xx=(w-(bb[2]-bb[0]))//2-bb[0] if (page,name) in v.CENTER else -bb[0]
   md.text((xx,(h-(bb[3]-bb[1]))//2-bb[1]),txt,font=font,fill=color);im.paste(mask,(x,y))
  if page=='previa':ImageDraw.Draw(im).rectangle((12,106,236,227),outline=THEME_COL);ImageDraw.Draw(im).rectangle((244,106,468,227),outline=THEME_COL)
 im.save(OUTDIR/f'previa_1_1_0_{page}.png');images[page]=im
order=['bluetooth','menu','painel1','painel2','painel3','painel4','painel5','painel6','sensores','racing','tempos','diagnostico','falha','monitor','ajustes','config','parear','senha','atualizar','concluido','sistema','perfis','nome','viagens','viagem','teste','alertas','alertcfg','avisos','aviso','aparencia','previa','ordem','economia','ecoconfig','manutencao','servico','servconfig','numero','veiculo']
out=Image.new('RGB',(2016,3696),v.BG);d=ImageDraw.Draw(out)
f=ImageFont.truetype(v.BOLD,33);small=ImageFont.truetype(v.FONT,18)
d.text((20,10),'EPROJECTS DRIVE 1.1.0',font=f,fill=v.WHITE)
d.text((20,54),'PREVIAS RENDERIZADAS DO PROJETO  |  480 x 320  |  DADOS ILUSTRATIVOS',font=small,fill=v.MUTED)
for i,page in enumerate(order):
 x=18+(i%4)*500;y=100+(i//4)*358
 d.text((x,y),v.CAPTIONS[page],font=small,fill=THEME_COL)
 out.paste(images[page],(x,y+26))
out.save(OUTDIR/'PRANCHA_DRIVE_1_1_0.png')
# Actual sprite compositor must produce the same pixels for incremental updates.
checks=0
for n in range(1,7):
 for box in v.value_boxes[n]:
  x,y,w,h=box;oldtext='0';oldim=Image.new('RGB',(w,h),v.CARD)
  number(oldim,(0,0,w,h),oldtext,0 if n==1 else 1 if n==2 else 2)
  for text in ['9','10','99','100','999','1000','1001','-1','-64.0','-63.5','0.0','0.1','9.40','9.41','10.00','9.40','14.10','14.11','65535']:
   expected=Image.new('RGB',(w,h),v.CARD);number(expected,(0,0,w,h),text,0 if n==1 else 1 if n==2 else 2)
   # Independent native sprite dimensions / origin determine reusability.
   def choose(s):
    for g in v.glyphs[0 if n==1 else 1 if n==2 else 2:]:
     ww=sum(g['dot'] if c=='.' else g['w'] for c in s)
     if ww<=w and g['h']<=h:return g,ww
   g,ww=choose(text);og,ow=choose(oldtext)
   same=g['first']==og['first'] and ww==ow and len(text)==len(oldtext) and all((a=='.')==(b=='.') for a,b in zip(text,oldtext))
   if not same:oldim=Image.new('RGB',(w,h),v.CARD)
   xx=(w-ww)//2;yy=(h-g['h'])//2
   for j,ch in enumerate(text):
    if ch=='.' or not same or ch!=oldtext[j]:glyph(oldim,xx,yy,g,ch)
    xx+=g['dot'] if ch=='.' else g['w']
   assert ImageChops.difference(oldim,expected).getbbox() is None,(n,oldtext,text)
   oldtext=text;checks+=1
print(json.dumps(dict(previas=40,comparacoes_incrementais=checks,prancha=str(OUTDIR/'PRANCHA_DRIVE_1_1_0.png')),indent=2))

# Duas paginas do mesmo perfil com 12 indicadores; seis por pagina.
from PIL import ImageDraw
for pg,ids,nums in [(1,[0,1,2,3,4,8],['3620','68','92','102','38','14.10']),(2,[7,15,13,9,10,11],['1.50','0.48','3.80','18.60','22.0','65.0'])]:
 im=b.ASSETS[b.BACKGROUND_MAP['painel6']].copy()
 im.paste(b.ASSETS[v.header_first+1],(299,10))
 native(im,'painel6','tConn','OBD conectado');native(im,'painel6','tBanner','RACING');native(im,'painel6','tPager',str(pg)+'/2')
 for slot,idx in enumerate(ids):
  native(im,'painel6','tLabel'+str(slot),v.labels[idx])
  native(im,'painel6','tUnit'+str(slot),v.units[idx])
  number(im,v.value_boxes[6][slot],nums[slot],2)
 im.save(OUTDIR/f'painel_12_pagina_{pg}.png')

nov=Image.new('RGB',(1000,742),v.BG);nd=ImageDraw.Draw(nov)
for i,page in enumerate(['economia','manutencao','servconfig','numero']):
 x=12+(i%2)*494;y=12+(i//2)*365
 nd.text((x,y),v.CAPTIONS[page],font=ImageFont.truetype(v.FONT,17),fill=THEME_COL)
 nov.paste(images[page],(x,y+28))
nov.save(OUTDIR/'NOVIDADES_1_1_0.png')

# Reproduz a pagina 2 da foto e verifica os trinta nomes nas quatro paginas.
catalog=json.loads((ROOT/'signals.json').read_text(encoding='utf8'))
select_order=[0,1,2,3,4,8,6,5,7,15,9,13,16,28,10,11,12,14,17,18,19,20,21,22,23,24,25,26,27,29]
for pg in range(4):
 im=b.ASSETS[b.BACKGROUND_MAP['sensores']].copy();native(im,'sensores','tConn','MODO TESTE');native(im,'sensores','tSelected','1 / 12');native(im,'sensores','tSelPage',str(pg+1)+' / 4');native(im,'sensores','tBanner','DRIVE')
 im.paste(b.ASSETS[v.header_first+2],(299,10))
 for row in range(8):
  at=pg*8+row;label=catalog[select_order[at]]['label'] if at<30 else ''
  native(im,'sensores','tOpt'+str(row),label)
  x,y=v.selector_boxes[row];im.paste(b.ASSETS[v.checkbox_first],(x+7,y+6))
  if at<30:assert label
 im.save(OUTDIR/f'selecao_30_pagina_{pg+1}.png')
# Todo separador tem pixels claros e cauda dentro da celula.
for g in v.glyphs:
 im=Image.new('RGB',(g['dot'],g['h']),v.CARD);glyph(im,0,0,g,'.')
 diff=ImageChops.difference(im,Image.new('RGB',im.size,v.CARD));assert diff.getbbox() is not None
 assert sum(1 for px in im.get_flattened_data() if px!=v.CARD)>=6
