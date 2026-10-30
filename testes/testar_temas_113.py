from pathlib import Path
import os,subprocess,json,re,sys
r=Path(__file__).resolve().parent.parent;t=r/'testes'
env=os.environ.copy();env['PATH']=r'C:\msys64\ucrt64\bin;'+env['PATH']
s=(t/'panel_actual_1_0_15.cpp').read_text(encoding='utf-8')
s=s.replace('#include "../firmware/NextionBluetooth/PanelUi.h"','#include "../firmware/NextionBluetooth/PanelUi.h"\n#include "../firmware/NextionBluetooth/ThemeUi.h"')
s=s.replace('uint16_t themeAccent(){return UI_ACCENT;}','unsigned testTheme=0;uint16_t themeAccent(){static const uint16_t c[]={64448,14047,2016,65535};return c[testTheme];}')
s=s.replace('void picture(unsigned x,unsigned y,unsigned id){','void picture(unsigned x,unsigned y,unsigned id){if(id<THEME_BASE_COUNT)id=THEME_PICS[testTheme][id];')
s=s.replace('int main(){','int main(int argc,char**argv){testTheme=argc>1?unsigned(argv[1][0]-48):0;assert(testTheme<4);')
p=t/'panel_theme_actual_113.cpp';p.write_text(s,encoding='utf-8');exe=p.with_suffix('.exe')
a=subprocess.run([r'C:\msys64\ucrt64\bin\g++.exe','-std=c++17','-O2',str(p),'-o',str(exe)],capture_output=True,text=True,env=env);assert a.returncode==0,a.stderr
reports=[]
for theme in range(4):
 (r/f'assets/tema{theme}').mkdir(exist_ok=True)
 a=subprocess.run([str(exe),str(theme)],capture_output=True,text=True,env=env);assert a.returncode==0,a.stderr
 (t/f'panel_commands_113_tema{theme}.log').write_text(a.stdout,encoding='utf-8')
 a=subprocess.run([sys.executable,str(t/'verificar_painel_113.py'),str(theme)],capture_output=True,text=True);assert a.returncode==0,a.stdout+a.stderr
 reports.append(json.loads(a.stdout))
sys.path.insert(0,str(r/'ihm/projeto'))
from hmi_binario import read_hmi,read_page
new=read_hmi((r/'ihm/EPROJECTS_DRIVE_1_1_3.HMI').read_bytes())
old_actions=json.loads((t/'baseline_acoes_1_0_20.json').read_text(encoding='utf-8'))
def actions(items):
 result=[]
 for name,data in items.items():
  if not name.endswith('.pa'):continue
  _,parts=read_page(data)
  for attrs,events in parts:
   for event,lines in events.items():
    if any('@DO:' in x for x in lines):result.append((name,attrs['objname'][2].decode(),event,tuple(lines)))
 return sorted(result)
assert json.loads(json.dumps(actions(new)))==old_actions,'Changed action/gesture contract'
meta=json.loads((r/'assets/theme_1_1_3.json').read_text(encoding='utf-8'));assert len(meta['patches'])==40
for page,groups in meta['patches'].items():
 assert len(groups)==4
 for group in groups:
  for x,y,i in group:
   import struct
   w,h=struct.unpack_from('<HH',new[str(i)+'.i'],12)
   assert x>=0 and y>=0 and x+w<=480 and y+h<=320
layout=json.loads((r/'assets/layouts_1_1_3.json').read_text(encoding='utf-8'));light=layout['light_first']
for mapping in meta['mapping']:
 for i in range(light,light+12):assert mapping[i]==i,'Semantic shift lamp recolored'
result={'themes':4,'pages_per_theme':40,'action_handlers_preserved':len(actions(new)),'shift_lamps_preserved':True,'panel_frames':sum(x['actual_cpp_frames'] for x in reports),'numeric_regions_pixel_exact':sum(x['numeric_boxes_pixel_exact'] for x in reports),'max_frame_bytes':max(x['max_panel_frame_bytes'] for x in reports),'result':'PASS'}
(t/'temas_113.json').write_text(json.dumps(result,indent=2),encoding='utf-8');print(json.dumps(result,indent=2))
