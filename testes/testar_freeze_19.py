from pathlib import Path
import re,subprocess,os,json
r=Path(__file__).resolve().parent.parent;t=r/'testes';fw=r/'firmware/NextionBluetooth'
main=(fw/'NextionBluetooth.ino').read_text(encoding='utf-8')
common=r'''
#include <string>
#include <vector>
#include <atomic>
#include <cassert>
#include <iostream>
#include <algorithm>
#include <map>
#include <cstring>
#include "../firmware/NextionBluetooth/FreezeFrame.h"
#include "../firmware/NextionBluetooth/Odometer.h"
#include "../firmware/NextionBluetooth/ObservedFault.h"
#include "../firmware/NextionBluetooth/PanelUi.h"
#include "../firmware/NextionBluetooth/UiSession.h"
using std::min;using std::max;
class String{public:std::string s;String(const char*p=""):s(p){}String(const std::string&p):s(p){}
 template<class T,typename std::enable_if<std::is_arithmetic<T>::value,int>::type=0>String(T x):s(std::to_string(x)){}
 const char*c_str()const{return s.c_str();}unsigned length()const{return s.size();}
 String substring(unsigned a)const{return s.substr(a);}String substring(unsigned a,unsigned b)const{return s.substr(a,b-a);}
 bool startsWith(const char*p)const{return s.rfind(p,0)==0;}int indexOf(char c)const{auto p=s.find(c);return p==std::string::npos?-1:p;}int indexOf(const char*c)const{auto p=s.find(c);return p==std::string::npos?-1:p;}
 void trim(){auto a=s.find_first_not_of(" \t\r\n");if(a==std::string::npos){s.clear();return;}s=s.substr(a,s.find_last_not_of(" \t\r\n")-a+1);}
 void toUpperCase(){for(auto&c:s)c=toupper((unsigned char)c);}void replace(char a,char b){std::replace(s.begin(),s.end(),a,b);}
 String&operator+=(const String&o){s+=o.s;return *this;}friend String operator+(const String&a,const String&b){return a.s+b.s;}bool operator==(const String&o)const{return s==o.s;}bool operator!=(const String&o)const{return s!=o.s;}
};
enum JobType{READ_FREEZE};enum EventType{FF_BEGIN,FF_VALUE,FF_FINISH,FF_MILEAGE};
struct Job{JobType type;uint32_t request=0,ecu=0;uint16_t dtc=0;bool ecuKnown=false;};
struct Event{EventType type;uint32_t at=0,detail=0,number=0;bool valid=false;char text[96]={};};
uint32_t clockMs=100;uint32_t millis(){return clockMs;}
constexpr int pdTRUE=1;unsigned pdMS_TO_TICKS(unsigned n){return n;}
struct Log{void write(const char*,const char*){}template<class...T>void format(const char*,const char*,T...) {}}diagnosticLog;
'''
reader=(fw/'FreezeReader.cpp').read_text(encoding='utf-8').replace('#include "ObdReader.h"','')
worker=common+r'''
std::vector<Event>emitted;bool queueOk=true;
int xQueueSend(void*,const Event*e,unsigned){if(!queueOk)return 0;emitted.push_back(*e);return pdTRUE;}
class ObdReader{public:
 bool running=true,diagnosing=false,synchronized=true,link=true,startOk=true,resyncOk=true;std::atomic<bool>stopRequested{false},diagnosticCancel{false};void*queue=this;
 unsigned protocol=6,fixture=0,ownerReads=0,commands=0,cancelAt=0,stopAt=0,disconnectAt=0;uint16_t code=0x0300;uint32_t ecu=0x7e8;std::vector<std::string>tx;std::vector<std::string>infos;
 bool connected(){return link;}bool start(){running=startOk;return startOk;}bool resync(){return synchronized=resyncOk;}void info(const char*s){infos.push_back(s);}
 bool freezeEvent(EventType,uint32_t,unsigned,uint32_t,const char*,bool=false);void freezeFrame(const Job&);
 std::string response(unsigned pid,uint32_t raw,unsigned bytes,unsigned frame=0,uint32_t source=0){
  if(!source)source=protocol<6?0x416b10:protocol==7?0x18daf110:ecu;
  char b[100];std::string s;unsigned h=protocol<6?6:protocol==7?8:3;snprintf(b,sizeof(b),"%0*lX",h,(unsigned long)source);s=b;
  if(protocol>=6){snprintf(b,sizeof(b),"%02X",bytes+3);s+=b;}
  snprintf(b,sizeof(b),"42%02X%02X",pid,frame);s+=b;
  for(unsigned i=0;i<bytes;++i){snprintf(b,sizeof(b),"%02X",(unsigned)(raw>>(8*(bytes-i-1)))&255);s+=b;}
  if(protocol<6)s+="AA";return s+"\r>";
 }
 bool read(const char*cmd,String&reply,uint32_t){
  tx.push_back(cmd);++commands;clockMs+=20;
  if(commands==cancelAt){diagnosticCancel=true;synchronized=false;return false;}
  if(commands==stopAt){stopRequested=true;synchronized=false;return false;}
  if(commands==disconnectAt){link=false;synchronized=false;return false;}
  if(std::string(cmd)=="ATDPN"){char b[4];snprintf(b,sizeof(b),"A%u",protocol);reply=b;return true;}
  if(std::string(cmd).rfind("AT",0)==0){reply="OK";if(fixture==9&&std::string(cmd)=="ATH0"){reply="?";}return true;}
  assert(strlen(cmd)==6&&cmd[0]=='0'&&cmd[1]=='2'&&cmd[4]=='0'&&cmd[5]=='0');
  unsigned pid=(dtcHex(cmd[2])<<4)|dtcHex(cmd[3]);
  if(pid==2){
   ++ownerReads;unsigned current=code;
   if(fixture==1)current=0;if(fixture==2)current=0x0133;if(fixture==4&&ownerReads>1)current=0x0133;
   if(fixture==10){reply="?";return true;}
   reply=response(2,current,2);
   if(fixture==11){reply=response(2,current,2,0,0x7e9);}
   return true;
  }
  if(pid==0||pid==32||pid==64){
   uint32_t maps[3]={};for(unsigned field=0;field<FF_FIELD_COUNT;++field){unsigned p=SIGNALS[FF_SIGNALS[field]].pid;maps[p/32]|=1UL<<(32-p%32);}maps[0]|=1;maps[1]|=1;
   if(fixture==6)maps[pid/32]=0;
   if(fixture==7){reply="NO DATA";return true;}
   reply=response(pid,maps[pid/32],4);return true;
  }
  if(pid==0xa6){if(fixture>=12&&fixture<=15)reply=response(0xa6,fixture==13?0:1234567,4,fixture==15?1:0,fixture==14?0x7e9:0);else reply="NO DATA";return true;}
  unsigned id=SIGNAL_COUNT;for(unsigned i=0;i<SIGNAL_COUNT;++i)if(SIGNALS[i].pid==pid&&SIGNALS[i].bytes){id=i;break;}assert(id<SIGNAL_COUNT);
  if(fixture==3&&pid==12){reply="7E804410C0D98\r>";return true;}
  if(fixture==5){reply="NO DATA";return true;}
  if(fixture==8&&pid==12){reply=response(pid,3480,2,1);return true;}
  uint32_t raw=id==0?3480:id==1?0:id==2?130:id==7?90:id==13?100:id==16?4500:100;
  reply=response(pid,raw,SIGNALS[id].bytes);return true;
 }
};
'''+reader+r'''
Event finish(){assert(!emitted.empty()&&emitted.back().type==FF_FINISH);return emitted.back();}
int main(){
 Job job={READ_FREEZE,42,0x7e8,0x0300,true};
 for(unsigned protocol:{6U,7U,3U}){
  ObdReader o;o.protocol=protocol;Job j=job;if(protocol==7)j.ecu=0x18daf110;if(protocol==3){j.ecu=0;j.ecuKnown=false;}
  emitted.clear();o.freezeFrame(j);assert(finish().detail==FF_OK&&finish().at==42&&o.running&&!o.diagnosing&&o.ownerReads==2);
  unsigned values=0;for(auto&e:emitted)if(e.type==FF_VALUE){++values;if(e.detail==0)assert(e.number==870);if(e.detail==1)assert(e.number==0);if(e.detail==2)assert(e.number==90);}
  assert(values==FF_FIELD_COUNT&&o.tx[o.tx.size()-2]=="ATH0"&&o.tx.back()=="ATS0");
  for(auto&cmd:o.tx)assert(cmd=="ATDPN"||cmd=="ATS1"||cmd=="ATD0"||cmd=="ATCAF1"||cmd=="ATH1"||cmd=="ATH0"||cmd=="ATS0"||cmd.rfind("02",0)==0);
 }
 std::map<unsigned,unsigned>expect={{1,FF_EMPTY},{2,FF_OTHER_DTC},{3,FF_PARTIAL},{4,FF_CHANGED},{5,FF_EMPTY},{6,FF_EMPTY},{7,FF_OK},{8,FF_PARTIAL},{9,FF_ERROR},{10,FF_UNSUPPORTED},{11,FF_EMPTY}};
 for(auto&f:expect){ObdReader o;o.fixture=f.first;emitted.clear();o.freezeFrame(job);assert(finish().detail==f.second);if(f.first==1||f.first==2||f.first==10||f.first==11)for(auto&e:emitted)assert(e.type!=FF_VALUE);}
 for(unsigned fixture:{12U,13U,14U,15U}){ObdReader o;o.fixture=fixture;emitted.clear();o.freezeFrame(job);assert(finish().detail==FF_OK);unsigned mileages=0;for(auto&e:emitted)if(e.type==FF_MILEAGE){++mileages;assert(e.at==42&&e.number==(fixture==13?0:1234567));}assert(mileages==(fixture==12||fixture==13));}
 for(unsigned cancelAt:{1U,6U,12U}){ObdReader o;o.cancelAt=cancelAt;emitted.clear();o.freezeFrame(job);assert(finish().detail==FF_CANCELLED&&o.running);}
 {ObdReader o;o.stopAt=12;emitted.clear();o.freezeFrame(job);assert(finish().detail==FF_CANCELLED&&!o.running);}
 {ObdReader o;o.disconnectAt=12;emitted.clear();o.freezeFrame(job);assert(finish().detail==FF_ERROR&&!o.running);}
 {ObdReader o;o.running=false;emitted.clear();o.freezeFrame(job);assert(finish().detail==FF_OK&&!o.running);}
 {ObdReader o;o.running=false;o.startOk=false;emitted.clear();o.freezeFrame(job);assert(finish().detail==FF_ERROR&&!o.running);}
 std::cout<<"PASS: leitor real FreezeReader; CAN 11/29 e legado, 15 valores, codigo/ECU/frame errados, ausencia, parcial, registro substituido, cancelamento/stop/desconexao, restauracao ATH0/ATS0 e estado anterior; somente comandos de leitura.\n";
}
'''
ui=common+r'''
struct Entry{uint16_t value;char ecu[12];};struct Group{Entry entries[64];unsigned count;};Group dtcGroups[3]={};unsigned dtcTab=0,dtcSelected=0;ObservedFaults observedFaults={};
FreezeSnapshot frozen={};uint32_t freezeRequest=0;bool freezeOpen=false,freezeBusy=false,freezePainted=false;unsigned freezePage=0;String freezeStatus="",freezeShown[16];
bool linkUp=true,dirty=false;std::atomic<bool>busy{false},demoActive{false},demoRequested{false};uint32_t autoStartAt=0,alertLastDataAt=0;bool alertExpected=false;
void*jobs=(void*)1;bool queueAccept=true;unsigned queued=0;Job sent={};
int xQueueSend(void*,const Job*j,unsigned){if(!queueAccept)return 0;sent=*j;++queued;return 1;}
struct MockObd{unsigned cancelled=0;void cancelDiagnostics(){++cancelled;}void prepareStart(){}void prepareDiagnostics(){}}obd;
UiSession uiSession={};int activePage=14;
std::vector<std::string>commands;unsigned frameBytes=0;
uint16_t themeAccent(){return UI_ACCENT;}
void command(const String&s){commands.push_back(s.s);frameBytes+=s.length()+3;}
String safeText(const String&s,unsigned n){return s.s.substr(0,n);}
void indicatorText(unsigned x,unsigned y,unsigned w,unsigned h,const String&s,uint16_t c=65535,uint16_t bg=UI_CARD){assert(x+w<=480&&y+h<=320);command("xstr "+String(x)+","+String(y)+","+String(w)+","+String(h)+",0,"+String(c)+","+String(bg)+",1,1,1,\""+safeText(s,38)+"\"");}
void navigate(const String&,int p){activePage=p;freezeOpen=false;freezePainted=false;}
void resetFreezePaint(){freezePainted=false;for(auto&v:freezeShown)v="\x01";}
'''+main[main.index('String freezeObservedDate(){'):main.index('\nvoid resetFreezePaint()',main.index('String freezeObservedDate(){'))]+r'''
#include "../firmware/NextionBluetooth/FreezeUi.h"
'''
a=main.index('      if(e.at!=freezeRequest||frozen.simulated)continue;')
b=main.index('\n    }else if(e.type==DTC_CLEAR_FINISH)',a)
consume=main[a:b].replace('continue;','return;')
ui+='\nvoid consumeFreeze(const Event&e){\n'+consume+'\n}\n'
ui+=r'''
bool has(const char*s){for(auto&c:commands)if(c.find(s)!=std::string::npos)return true;return false;}
int main(){
 dtcGroups[0].count=1;dtcGroups[0].entries[0].value=0x0300;strcpy(dtcGroups[0].entries[0].ecu,"7E8");uiSession.compatible=1;uiSession.active=14;uiSession.token=1;
 freezeTap(30,245);assert(freezeOpen&&freezeBusy&&queued==1&&sent.dtc==0x0300&&sent.ecuKnown&&sent.ecu==0x7e8&&sent.request==freezeRequest);
 frozen.valid=(1UL<<FF_FIELD_COUNT)-1;int32_t sample[FF_FIELD_COUNT]={870,0,90,180,47,90,420,350,4500,1410,38,-16,23,101,98};for(unsigned i=0;i<FF_FIELD_COUNT;++i)frozen.values[i]=sample[i];freezeBusy=false;busy=false;frozen.state=FF_OK;freezeStatus="Dados gravados pela ECU / frame 00";
 uint32_t day;fleetDay(2026,10,26,&day);observedRecord(&observedFaults,0x0300,"7E8",1,day);frozen.hasMileage=true;frozen.mileage10=1234567;
 for(freezePage=0;freezePage<4;++freezePage){resetFreezePaint();commands.clear();frameBytes=0;renderFreeze();assert(frameBytes<3000&&has("FREEZE FRAME"));
  if(freezePage==0){assert(has("870 rpm")&&has("0 km/h")&&has("90 C"));}
  if(freezePage==1){assert(has("0,90 bar abs")&&has("3,50 bar")&&has("450,0 bar"));}
  if(freezePage==3)assert(has("26/10/2026")&&has("123456,7 km")&&has("Sem dado generico")&&has("nao e a data da falha"));
  std::cout<<"FRAME "<<freezePage<<"\n";for(auto&c:commands)std::cout<<c<<"\n";
  commands.clear();renderFreeze();assert(commands.empty());
 }
 freezePage=0;freezeBusy=false;busy=false;frozen.valid=0;commands.clear();renderFreeze();assert(has("---"));commands.clear();renderFreeze();assert(commands.empty());
 uint32_t req=freezeRequest;Event e={FF_VALUE,req-1,0,9999,true,{}};consumeFreeze(e);assert(!frozen.valid);e.at=req;consumeFreeze(e);assert(frozen.valid==1&&frozen.values[0]==9999);
 e={FF_FINISH,req,FF_CHANGED,0x7e8,true,{}};consumeFreeze(e);assert(!frozen.valid&&frozen.state==FF_CHANGED&&!freezeBusy);
 frozen.simulated=true;e={FF_VALUE,req,0,123,true,{}};consumeFreeze(e);assert(!frozen.valid);
 frozen.simulated=false;freezeBusy=true;freezeTap(20,230);assert(obd.cancelled==1);freezeTap(200,230);assert(!freezeOpen&&activePage==14&&obd.cancelled==2);
 freezeBusy=false;busy=false;demoActive=true;freezeOpen=true;startFreeze();assert(frozen.simulated&&frozen.valid&&queued==1&&frozen.values[0]==2340);
 dtcTab=1;dtcGroups[1].count=1;dtcGroups[1].entries[0].value=0x0108;strcpy(dtcGroups[1].entries[0].ecu,"SIMULADO");startFreeze();assert(!frozen.valid&&frozen.state==FF_EMPTY&&queued==1);
 demoActive=false;busy=true;startFreeze();assert(!frozen.valid&&frozen.state==FF_ERROR&&queued==1);busy=false;linkUp=false;startFreeze();assert(!frozen.valid&&frozen.state==FF_ERROR&&queued==1);
 linkUp=true;queueAccept=false;startFreeze();assert(!freezeBusy&&!busy&&frozen.state==FF_ERROR&&queued==1);
 freezeBusy=true;frozen.valid=1;frozen.hasMileage=true;busy=true;finishFreezeIfIdle();assert(freezeBusy&&frozen.valid==1);busy=false;finishFreezeIfIdle();assert(freezeBusy&&frozen.valid==1);clockMs+=1000;finishFreezeIfIdle();assert(!freezeBusy&&!frozen.valid&&!frozen.hasMileage&&frozen.state==FF_ERROR);
 std::cout<<"PASS: UI real FreezeUi e consumidor de eventos; 3 paginas, 0/870/0,90/3,50/450,0, frame <3000 bytes, cache sem piscada, requests antigos ignorados, simulacao isolada, cancelar/voltar e fila ocupada.\n";
}
'''
env=os.environ.copy();env['PATH']=r'C:\msys64\ucrt64\bin;'+env['PATH'];results={}
for name,source in [('freeze_reader_actual_1_0_19',worker),('freeze_ui_actual_1_0_19',ui)]:
 p=t/(name+'.cpp');p.write_text(source,encoding='utf-8')
 run=subprocess.run([r'C:\msys64\ucrt64\bin\g++.exe','-std=c++17','-O2',str(p),'-o',str(p.with_suffix('.exe'))],capture_output=True,text=True,env=env);assert run.returncode==0,run.stderr
 run=subprocess.run([str(p.with_suffix('.exe'))],capture_output=True,text=True,env=env);assert run.returncode==0,run.stdout+run.stderr
 (t/(name+'.log')).write_text(run.stdout,encoding='utf-8');print(run.stdout.splitlines()[-1]);results[name]='PASS'
assert 'sample(' not in reader and 'read("04"' not in reader and 'freezeParse(reply.c_str(),headers,2,0,2,job.ecuKnown,job.ecu' in reader
assert 'if(freezeOpen)return;' in main and 'if(page==13||page==14)wire("sendxy=1");' in main
(t/'freeze_frame_1_0_19.json').write_text(json.dumps(results,indent=2),encoding='utf-8')
