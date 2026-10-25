from pathlib import Path
import sys,json,struct,re,hashlib
r=Path(__file__).resolve().parent.parent;sys.path.insert(0,str(r/'ihm/projeto'))
import criar_drive_1_0_14 as v
b=v.b;items=b.read_hmi(b.OUTPUT.read_bytes());mem={};targets=0
assert len(b.PAGES)==40
assert b'ui=1014,navid=0' in items['Program.s']
for pid,page in enumerate(b.PAGES):
 _,parts=b.read_page(items[f'{pid}.pa']);names=[a['objname'][2].decode() for a,e in parts]
 assert len(set(names))==len(names);touch=[]
 for a,ev in parts:
  n=a['objname'][2].decode()
  if 'x' in a:
   x,y,w,h=[int.from_bytes(a[k][2],'little') for k in ['x','y','w','h']]
   assert w>=2 and h>=2 and x+w<=480 and y+h<=320,(page,n,x,y,w,h)
   if a['type'][2]==b'm':touch.append((n,x,y,w,h));targets+=1
  for lines in ev.values():
   for line in lines:
    assert not line.startswith('page '),(page,n,line)
    assert 'ESP32' not in line
    if '.txt=' in line:assert line.split('.txt=')[0] in names,(page,n,line)
   if n.startswith('h') and lines:
    assert lines[0]=='prints "@DO:",0' and lines[1]=='prints tAck.txt,0',(page,n,lines)
 for i,(n,x,y,w,h) in enumerate(touch):
  for nn,xx,yy,ww,hh in touch[i+1:]:assert x+w<=xx or xx+ww<=x or y+h<=yy or yy+hh<=y,(page,n,nn)
 load=parts[0][1]['codesloadend']
 assert f'prints "@HMI:1014:{v.ui_signature}",0' in load
 assert load[-4:]==['covx navid,tAck.txt,0,0',f'prints "@READY:{pid}:",0','prints tAck.txt,0','printh 0A']
 mem[page]=sum(int.from_bytes(a['txt_maxl'][2],'little')+1 for a,e in parts if 'txt_maxl' in a)
 assert mem[page]<2500
assert b'1812' not in b''.join(data for name,data in items.items() if name.endswith('.pa') or name=='Program.s')
raw=0
for i,im in enumerate(b.ASSETS):
 data=items[f'{i}.i'];w,h,n=struct.unpack_from('<HHI',data,12)
 assert (w,h)==im.size and n==w*h*2 and len(data)==24+n;raw+=n
assert raw<15000000,raw
catalog=json.loads((r/'signals.json').read_text(encoding='utf8'));assert len(catalog)==30
cases=0
for count in range(1,7):
 for slot in range(count):
  x,y,w,h=v.value_boxes[count][slot]
  for sig in catalog:
   values=[-255,255] if sig.get('derived') else [int(raw*sig['mul']/sig['div'])+sig['offset'] for raw in ([0,1,127,255] if sig['bytes']==1 else [0,1,32767,65535])]
   for value in values:
    d=sig['decimals'];a=abs(value);text=('-' if value<0 else '')+(str(a) if not d else f'{a//10**d}.{a%10**d:0{d}d}')
    assert any(g['h']<=h and sum(g['dot'] if c=='.' else g['w'] for c in text)<=w for g in v.glyphs),(count,slot,sig['label'],text)
    cases+=1
source=(r/'firmware/NextionBluetooth/NextionBluetooth.ino').read_text(encoding='utf8')
assert 'command("page ' not in source
assert 'wire("page "+String(UI_PAGES[target]))' in source
assert 'if(hmiV12&&!uiCanDraw(&uiSession))return;' in source
assert 'if(hmiV12)return;' in source and 'uiAction(&uiSession,token)' in source
assert 'radioQuiescent=!stillConnected' in source
assert '!parser.receiving()&&!touchGesture.used' in source
assert 'handle(String("DO:")+String(uiSession.token)' in source
demo=(r/'firmware/NextionBluetooth/DemoMode.h').read_text(encoding='utf8')
assert 'demoSavedRace=racing;demoSavedTrips=trips' in demo and 'racing=demoSavedRace' in demo
features=(r/'firmware/NextionBluetooth/DriveFeatures.h').read_text(encoding='utf8')
assert 'if(demoActive){tripDirty=false;return;}' in features
assert 'if(demoActive)return;' in source
assert 'renderExperienceHeader();' in source and 'loadDrive();loadExperience();loadFleet();' in source
assert 'if(handleExperience(line))return;' in source
assert 'profileSetSignals(&profileStore,activeProfile,mask)' in source
assert 'activeProfile=profileSelected;selectedSignals=profileStore.slots[profileSelected].mask;' in source
assert 'if(activePage==9&&target!=9&&selectionSaveAt)persistSelection();' in source
assert "if(ch=='.')drawDecimal" in source and "if(c=='.')drawDecimal" in source
assert 'else picture(x,y,g->first+id)' in source
assert 'tClock' in v.HIDDEN['racing']
assert {'RACE:ZERO','RACE:TIMES','RACE:REARM','RACE:EXIT','UI:MONITOR'} <= {a[5] for a in b.ACTIONS['racing']}
selector=source[source.index('void renderSelection()'):source.index('struct DtcUiEntry')]
assert 'SHORT_LABELS[index]' in selector and 'SELECT_PICS[index]' not in selector
order=[int(x) for x in re.search(r'SELECT_ORDER\[SIGNAL_COUNT\]=\{([^}]+)',source).group(1).split(',')]
labels=json.loads('['+re.search(r'SHORT_LABELS\[SIGNAL_COUNT\]=\{([^}]+)',source).group(1)+']')
assert sorted(order)==list(range(30)) and len(labels)==30 and all(labels)
from PIL import ImageFont
font=ImageFont.truetype(v.FONT,15)
assert all(font.getlength(label)<=174 for label in labels)


experience=(r/'firmware/NextionBluetooth/ExperienceUi.h').read_text(encoding='utf8')
assert 'styleDraft=currentExperience();styleEditing=true;' in experience
assert 'if(experienceDemo)return;' in experience
assert 'realAlertHistory=alertHistory' in experience and 'else alertHistory=realAlertHistory;' in experience
assert 'alertManualPause' in source and 'dtcBusy' in experience
assert 'obd.setWatchMask(alertWatchMask(c.alerts)|fleetWatchMask());' in experience
assert 'experienceAccent(v.accent)' in experience
reader=(r/'firmware/NextionBluetooth/ObdReader.cpp').read_text(encoding='utf8')
assert 'selectedMask.load()|watchMask.load()' in reader and 'alertRacingPoll' in reader
assert 'currentExperience().shiftRpm' in source
assert len(set(v.b.PAGES))==40
for page in b.PAGES:
 fields={x[0] for x in b.FIELDS[page]};assert 'tBanner' in fields
 if page not in ['atualizar','senha','concluido','parear']:assert any(a[4]=='hBanner' for a in b.ACTIONS[page])
assert {a[5] for a in b.ACTIONS['ajustes']} >= {'UI:ALERTS','UI:APPEARANCE','UI:DEMO','UI:UPDATE'}
assert 'page>'+'39' in (r/'firmware/NextionBluetooth/UiSession.h').read_text(encoding='utf8')

fleet=(r/'firmware/NextionBluetooth/FleetUi.h').read_text(encoding='utf8')
assert 'if(fleetDemo)return;' in fleet
assert 'realEconomyStore=economyStore' in fleet and 'economyStore=realEconomyStore' in fleet
assert 'realAgendaStore=agendaStore' in fleet and 'agendaStore=realAgendaStore' in fleet
assert 'vehicleClock={}' in fleet and 'agendaRuntime={}' in fleet
assert 'readings[27]' in fleet and 'fleetLive(11,30000)' in fleet
assert len({b.BACKGROUND_MAP[n] for n in ['economia','ecoconfig','manutencao','servico','servconfig','veiculo']})==1
assert b.BACKGROUND_MAP['numero']==b.BACKGROUND_MAP['senha']
assert {'UI:ECONOMY','UI:MAINTENANCE'} <= {a[5] for a in b.ACTIONS['menu']}
assert 'serviceExperience();serviceFleet();' in source
assert 'if(handleFleet(line))return;' in source
assert 'ENVIO AUTORIZADO' in (r/'firmware/NextionBluetooth/NextionMaintenance.h').read_text(encoding='utf8')
baseline=json.loads((r/'testes/baseline_protocolos_1_0_10.json').read_text(encoding='utf8'))
for name,expected in baseline.items():
 assert hashlib.sha256((r/'firmware/NextionBluetooth'/name).read_bytes()).hexdigest()==expected,name
report=dict(version='1.0.14',pages=40,sensors=30,resources=len(b.ASSETS),signature=v.ui_signature,pixels_rgb565=raw,max_text_buffers=max(mem.values()),touch_targets=targets,touch_overlaps=0,value_cases=cases,navigation='controller + token + READY + physical page',simulation='marked / transport stopped / real stores preserved',HMI_compile='PENDING',hardware_test='PENDING')
(r/'testes/validacao_1_0_14.json').write_text(json.dumps(report,indent=2),encoding='utf8')
print(json.dumps(report,indent=2))
