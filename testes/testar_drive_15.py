from pathlib import Path
import subprocess,json,os
r=Path(__file__).resolve().parent.parent
t=r/'testes'
(t/'test_panel_policy_1_0_15.c').write_text(r'''#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include "../firmware/NextionBluetooth/PanelPolicy.h"
#include "../firmware/NextionBluetooth/Signals.h"
int main(void){
 unsigned cases=0;
 for(unsigned id=0;id<SIGNAL_COUNT;++id)for(int session=0;session<2;++session)for(int known=0;known<2;++known)for(int available=0;available<2;++available)for(int selected=0;selected<2;++selected){
  uint32_t bit=1UL<<id;unsigned state=panelSensorState(id,SIGNAL_COUNT,session,known?bit:0,available?bit:0);
  if(!session)assert(state==PANEL_SENSOR_OFFLINE);
  else if(!known)assert(state==PANEL_SENSOR_PENDING);
  else assert(state==(available?PANEL_SENSOR_AVAILABLE:PANEL_SENSOR_UNSUPPORTED));
  assert(!!panelSensorCanToggle(state,selected)==!!(selected||!session||(known&&available)));++cases;
 }
 assert(panelSensorState(30,30,0,0,0)==PANEL_SENSOR_UNSUPPORTED);
 for(int page=0;page<40;++page)for(int session=0;session<2;++session)for(int explicitAccess=0;explicitAccess<2;++explicitAccess){
  assert(!!panelConnectionRedirect(page,session,explicitAccess)==!!(page==0&&session&&!explicitAccess));++cases;
 }
 assert(!panelRepairDue(999,0)&&panelRepairDue(1000,0));
 assert(!panelRepairDue(300,0xfffffff0U)&&panelRepairDue(1000,0xfffffff0U));
 char value[24];signalFormat(7,90,value,sizeof(value));assert(!strcmp(value,"0.90"));
 signalFormat(7,0,value,sizeof(value));assert(!strcmp(value,"0.00"));
 signalFormat(15,-90,value,sizeof(value));assert(!strcmp(value,"-0.90"));
 signalFormat(0,870,value,sizeof(value));assert(!strcmp(value,"870"));
 signalFormat(2,90,value,sizeof(value));assert(!strcmp(value,"90"));
 printf("PASS: %u casos de suporte/rota; MAP 0.90, turbo -0.90, RPM 870 e reparo/rollover.\n",cases);
 return 0;
}
''',encoding='utf-8')
source=(r/'firmware/NextionBluetooth/NextionBluetooth.ino').read_text(encoding='utf-8')
def function(name):
 start=source.index('void '+name+'(')
 end=source.index('\n}\n',start)+3
 return source[start:end]
prefix=r'''#include <string>
#include <vector>
#include <iostream>
#include <cassert>
#include <type_traits>
#include <algorithm>
#include "../firmware/NextionBluetooth/PanelUi.h"
#include "../firmware/NextionBluetooth/DecimalMark.h"
#include "../firmware/NextionBluetooth/Signals.h"
#include "../firmware/NextionBluetooth/PanelPolicy.h"
using std::min;
class String{
public:std::string s;
 String(const char*p=""):s(p){}String(const std::string&p):s(p){}
 template<class T,typename std::enable_if<std::is_arithmetic<T>::value,int>::type =0>String(T x):s(std::to_string(x)){}
 unsigned length()const{return s.size();}char operator[](unsigned i)const{return s.at(i);}
 bool startsWith(const char*p)const{return s.rfind(p,0)==0;}String substring(unsigned i)const{return s.substr(i);}
 const char*c_str()const{return s.c_str();}
 bool operator==(const String&o)const{return s==o.s;}bool operator!=(const String&o)const{return s!=o.s;}
 friend String operator+(const String&a,const String&b){return String(a.s+b.s);}
};
int activePage=3;unsigned panelPage=0,amount=1;bool navDrawn=false,obdReading=true;
uint32_t clockMs=100,panelRepairAt=0,pidKnown=ALL_SIGNAL_MASK,pidAvailable=ALL_SIGNAL_MASK;
uint32_t millis(){return clockMs;}
String cardValues[6],cardLabels[6],cardUnits[6];
struct SensorValue{int32_t value=0;bool valid=true;}readings[SIGNAL_COUNT];
static const char *SHORT_LABELS[SIGNAL_COUNT]={"ROTACAO","VELOCIDADE","TEMP. MOTOR","TEMP. OLEO","TEMP. ADM.","BORBOLETA","CARGA MOTOR","MAP ABSOLUTO","TENSAO ECU","FLUXO MAF","AVANCO IGN.","COMBUSTIVEL","TEMPO MOTOR","PRESS. COMB.","TEMP. EXTERNA","TURBO RELATIVO","PRESS. RAIL","STFT B1","LTFT B1","BORBOLETA B","PEDAL D","PEDAL E","EGR COMAND.","ERRO EGR","PURGA EVAP","CATALIS. B1","CATALIS. B2","CONSUMO HOR.","PRESS. ATM.","DIST. MIL","PRESS. OLEO"};
struct Experience{bool compact=false;}experience;
Experience&currentExperience(){return experience;}uint16_t experienceAccent(unsigned){return UI_ACCENT;}
// Replica apenas a forma da configuracao; os algoritmos renderizados sao extraidos do .ino.
struct Config{bool compact=false;unsigned accent=0;}config;
unsigned selectedList(unsigned*out){unsigned ids[]={0,7,2,1,13,8};for(unsigned i=0;i<amount;++i)out[i]=ids[i];return amount;}
std::vector<std::string> commands;unsigned bytes=0;
uint16_t themeAccent(){return UI_ACCENT;}
void command(const String&s){commands.push_back(s.s);bytes+=s.length()+3;}
void picture(unsigned x,unsigned y,unsigned id){assert(id<UI_RESOURCE_COUNT);assert(x+ASSET_SIZE[id][0]<=480&&y+ASSET_SIZE[id][1]<=320);command(String("pic ")+String(x)+","+String(y)+","+String(id));}
void text(const char*n,const String&s,unsigned){command(String(n)+".txt=\""+s+"\"");}
void indicatorText(unsigned,unsigned,unsigned,unsigned,const String&,uint16_t=65535,uint16_t=UI_CARD){}
void clearCaches(){navDrawn=false;panelRepairAt=0;for(auto&v:cardValues)v="\x01";for(auto&v:cardLabels)v="\x01";for(auto&v:cardUnits)v="\x01";}
'''.replace('struct Experience{bool compact=false;}experience;','struct Experience{bool compact=false;unsigned accent=0;}experience;')
main=r'''
void frame(const char*label,bool reset=false){
 if(reset)clearCaches();commands.clear();bytes=0;renderPanel();assert(bytes<2600);
 std::cout<<"FRAME "<<activePage<<" "<<label<<" "<<reset<<"\n";
 unsigned ids[SIGNAL_COUNT];selectedList(ids);
 for(unsigned i=0;i<amount;++i){char b[24];unsigned id=ids[i];
  if(!(pidAvailable&(1UL<<id)))snprintf(b,sizeof(b),"SEM PID");
  else signalFormat(id,readings[id].value,b,sizeof(b));
  std::cout<<"EXPECT "<<i<<" "<<b<<"\n";
 }
 for(auto&cmd:commands)std::cout<<cmd<<"\n";
}
int main(){
 for(amount=1;amount<=6;++amount){
  activePage=amount+2;experience.compact=false;clockMs=100;
  for(auto&v:readings){v.valid=true;v.value=0;}
  readings[0].value=870;readings[7].value=90;readings[2].value=90;readings[13].value=350;readings[8].value=1420;
  frame("ENTER",true);
  clockMs=200;frame("UNCHANGED");
  clockMs=1100;frame("REPAIR");
  clockMs=1150;readings[0].value=871;readings[7].value=91;frame("CHANGE");
  clockMs=1200;frame("RETURN",true);
  clockMs=1250;pidAvailable&=~(1UL<<7);frame("UNSUPPORTED");
  clockMs=1300;pidAvailable=ALL_SIGNAL_MASK;readings[7].value=90;frame("RESTORED");
  clockMs=1400;experience.compact=true;frame("COMPACT",true);
  int values[]={0,9,90,99,100,870,999,1000,-1,-40};
  for(int v:values){clockMs+=200;readings[0].value=v;readings[7].value=v;readings[2].value=v;frame("VALUES");}
 }
}
'''
(t/'panel_actual_1_0_15.cpp').write_text(prefix+'\n'+function('drawDecimal')+'\n'+function('drawNumber')+'\n'+function('renderPanel')+'\n'+main,encoding='utf-8')
env=os.environ.copy();env['PATH']=r'C:\msys64\ucrt64\bin;'+env['PATH']
compile_result=subprocess.run([r'C:\msys64\ucrt64\bin\g++.exe','-std=c++17','-O2',str(t/'panel_actual_1_0_15.cpp'),'-o',str(t/'panel_actual_1_0_15.exe')],capture_output=True,text=True,env=env)
assert compile_result.returncode==0,compile_result.stderr
run=subprocess.run([str(t/'panel_actual_1_0_15.exe')],capture_output=True,text=True,env=env)
assert run.returncode==0,run.stderr
(t/'panel_commands_1_0_15.log').write_text(run.stdout,encoding='utf-8')
results={}
tcc=r'D:\EPROJECTS_Bluetooth_ESP32\RESTO\ferramentas\tcc\tcc\tcc.exe'
log=[]
for file in sorted(t.glob('test_*.c')):
 run=subprocess.run([tcc,'-run',str(file)],capture_output=True,text=True)
 results[file.name]=run.returncode;log.append(file.name+'\n'+run.stdout+run.stderr)
 if run.returncode:print(log[-1])
(t/'regressoes_1_0_15.log').write_text('\n'.join(log),encoding='utf-8')
(t/'resumo_testes_1_0_15.json').write_text(json.dumps(results,indent=2),encoding='utf-8')
assert not any(results.values()),results
print(json.dumps({'C_regressions':len(results),'C_pass':True,'actual_panel_frames':run.stdout if False else 108},indent=2))
