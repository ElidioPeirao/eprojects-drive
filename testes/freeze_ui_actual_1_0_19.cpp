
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

struct Entry{uint16_t value;char ecu[12];};struct Group{Entry entries[64];unsigned count;};Group dtcGroups[3]={};unsigned dtcTab=0,dtcSelected=0;ObservedFaults observedFaults={};
FreezeSnapshot frozen={};uint32_t freezeRequest=0;bool freezeOpen=false,freezeBusy=false,freezePainted=false;unsigned freezePage=0;String freezeStatus="",freezeShown[16];
bool linkUp=true,dirty=false;std::atomic<bool>busy{false},demoActive{false},demoRequested{false};uint32_t autoStartAt=0,alertLastDataAt=0;bool alertExpected=false;
void*jobs=(void*)1;bool queueAccept=true;unsigned queued=0;Job sent={};
int xQueueSend(void*,const Job*j,unsigned){if(!queueAccept)return 0;sent=*j;++queued;return 1;}
struct MockObd{unsigned cancelled=0;void cancelDiagnostics(){++cancelled;}void prepareStart(){}void prepareDiagnostics(){}}obd;
UiSession uiSession={};int activePage=14;
std::vector<std::string>commands;unsigned frameBytes=0;
void command(const String&s){commands.push_back(s.s);frameBytes+=s.length()+3;}
String safeText(const String&s,unsigned n){return s.s.substr(0,n);}
void indicatorText(unsigned x,unsigned y,unsigned w,unsigned h,const String&s,uint16_t c=65535,uint16_t bg=UI_CARD){assert(x+w<=480&&y+h<=320);command("xstr "+String(x)+","+String(y)+","+String(w)+","+String(h)+",0,"+String(c)+","+String(bg)+",1,1,1,\""+safeText(s,38)+"\"");}
void navigate(const String&,int p){activePage=p;freezeOpen=false;freezePainted=false;}
void resetFreezePaint(){freezePainted=false;for(auto&v:freezeShown)v="\x01";}
String freezeObservedDate(){
 if(frozen.simulated)return "Simulada / modo teste";
 const auto &g=dtcGroups[dtcTab];if(dtcSelected>=g.count)return "Sem registro da sessao";
 const auto *row=observedFind(&observedFaults,g.entries[dtcSelected].value,g.entries[dtcSelected].ecu);
 if(!row||!row->dated)return "Data nao confirmada";
 FleetDate d=fleetDate(row->day);char b[20];snprintf(b,sizeof(b),"%02u/%02u/%04u",d.day,d.month,d.year);return b;
}
#include "../firmware/NextionBluetooth/FreezeUi.h"

void consumeFreeze(const Event&e){
      if(e.at!=freezeRequest||frozen.simulated)return;
      if(e.type==FF_BEGIN){frozen.state=FF_READING;freezeStatus=e.text;}
      else if(e.type==FF_MILEAGE){if(e.valid){frozen.mileage10=e.number;frozen.hasMileage=true;}}
      else if(e.type==FF_VALUE){if(e.detail<FF_FIELD_COUNT&&e.valid){frozen.values[e.detail]=(int32_t)e.number;frozen.valid|=1UL<<e.detail;}}
      else{freezeBusy=false;frozen.state=e.detail;frozen.ecu=e.number;freezeStatus=e.text;
       if(e.detail!=FF_OK&&e.detail!=FF_PARTIAL){frozen.valid=0;frozen.hasMileage=false;}
       alertLastDataAt=millis();alertExpected=false;
      }
      if(freezeOpen)dirty=true;
}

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
