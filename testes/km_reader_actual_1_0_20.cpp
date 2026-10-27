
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
enum JobType{READ_FREEZE,READ_KILOMETERS};enum EventType{FF_BEGIN,FF_VALUE,FF_FINISH,FF_MILEAGE,KM_BEGIN,KM_VALUE,KM_FINISH};
struct Job{JobType type;uint32_t request=0,ecu=0;uint16_t dtc=0;bool ecuKnown=false;};
struct Event{EventType type;uint32_t at=0,detail=0,number=0;bool valid=false;char text[96]={};};
uint32_t clockMs=100;uint32_t millis(){return clockMs;}
constexpr int pdTRUE=1;unsigned pdMS_TO_TICKS(unsigned n){return n;}
struct Log{void write(const char*,const char*){}template<class...T>void format(const char*,const char*,T...) {}}diagnosticLog;


std::vector<Event>events;int xQueueSend(void*,const Event*e,unsigned){events.push_back(*e);return 1;}
class ObdReader{public:
 bool running=true,diagnosing=false,synchronized=true,link=true,startOk=true,resyncOk=true;std::atomic<bool>stopRequested{false},diagnosticCancel{false};void*queue=this;unsigned fixture=0,protocol=6;std::vector<std::string>tx;
 bool connected(){return link;}bool start(){running=startOk;return startOk;}bool resync(){return synchronized=resyncOk;}void info(const char*){}
 bool freezeEvent(EventType,uint32_t,unsigned,uint32_t,const char*,bool=false);void odometer(const Job&);
 std::string packet(unsigned ecu,const char*prefix,uint32_t raw,unsigned size){char b[120];std::string s;snprintf(b,sizeof(b),protocol<6?"%06X":protocol==7?"%08X":"%03X",ecu);s=b;unsigned n=strlen(prefix)/2+size;if(protocol>=6){snprintf(b,sizeof(b),"%02X",n);s+=b;}s+=prefix;for(unsigned i=0;i<size;++i){snprintf(b,sizeof(b),"%02X",(raw>>(8*(size-i-1)))&255);s+=b;}if(protocol<6)s+="AA";return s+"\r";}
 bool read(const char*cmd,String&reply,uint32_t){
  tx.push_back(cmd);clockMs+=30;unsigned ecu=protocol<6?0x416b10:protocol==7?0x18daf110:0x7e8;
  if(std::string(cmd)=="ATDPN"){char b[8];snprintf(b,sizeof(b),"A%u",protocol);reply=b;return true;}
  if(std::string(cmd).rfind("AT",0)==0){reply=fixture==5&&std::string(cmd)=="ATH0"?"?":"OK";return true;}
  assert(std::string(cmd)=="01A6"||std::string(cmd)=="22F4A6"||std::string(cmd)=="0131"||std::string(cmd)=="0121");
  if(fixture==1){reply="NO DATA";return true;}
  if(fixture==2){diagnosticCancel=true;synchronized=false;return false;}
  if(fixture==6){synchronized=false;resyncOk=false;return false;}
  if(std::string(cmd)=="01A6"){
   if(fixture==3){synchronized=false;return false;}
   if(fixture==4){reply=packet(ecu,"4131",240,2);return true;}
   reply=packet(ecu,"41A6",1234567,4)+packet(ecu+1,"41A6",1234560,4);return true;
  }
  if(std::string(cmd)=="22F4A6"){reply=packet(ecu,"62F4A6",1234567,4);return true;}
  reply=packet(ecu,std::string(cmd)=="0131"?"4131":"4121",std::string(cmd)=="0131"?240:0,2);return true;
 }
};


bool ObdReader::freezeEvent(EventType type,uint32_t request,unsigned detail,uint32_t number,const char *message,bool valid){
 Event e={};e.type=type;e.at=request;e.detail=detail;e.number=number;e.valid=valid;snprintf(e.text,sizeof(e.text),"%s",message);
 return queue&&xQueueSend(queue,&e,pdMS_TO_TICKS(300))==pdTRUE;
}

void ObdReader::odometer(const Job &job){
 const bool resume=running;String reply;unsigned state=KM_ERROR,total=0,failures=0;bool ready=false;
 freezeEvent(KM_BEGIN,job.request,0,0,"Consultando quilometragem...");
 auto control=[&](const char *cmd)->bool{if(!read(cmd,reply,2000))return false;String s=reply;s.trim();s.toUpperCase();return s.indexOf("OK")>=0&&s.indexOf('?')<0&&s.indexOf("ERROR")<0;};
 do{
  if(!connected()||diagnosticCancel||stopRequested)break;
  if(!running&&!start())break;
  running=false;diagnosing=true;info("Consultando quilometragem; painel retoma ao concluir.");
  if(!read("ATDPN",reply,2000))break;
  unsigned protocol=dtcProtocol(reply.c_str());if(!protocol)break;
  unsigned headers=protocol>=6&&protocol<=9?(protocol==7||protocol==9?8:3):6;
  ready=control("ATS1");if(headers!=6)ready=ready&&control("ATD0")&&control("ATCAF1");ready=ready&&control("ATH1");if(!ready)break;
  static const char *commands[]={"01A6","22F4A6","0131","0121"};
  static const uint8_t prefixes[][3]={{0x41,0xa6,0},{0x62,0xf4,0xa6},{0x41,0x31,0},{0x41,0x21,0}};
  for(unsigned kind=0;kind<4;++kind){
   if(diagnosticCancel||stopRequested||!connected())break;
   if(kind==KM_UDS_TOTAL&&headers==6)continue;
   if(!read(commands[kind],reply,3000)){++failures;if(!synchronized&&!resync()){ready=false;break;}continue;}
   KilometerReply parsed;kilometerParse(reply.c_str(),headers,prefixes[kind],kind==KM_UDS_TOTAL?3:2,kilometerTotal(kind)?4:2,&parsed);
   if(parsed.malformed){++failures;continue;}
   for(unsigned i=0;i<parsed.count;++i){char ecu[12];snprintf(ecu,sizeof(ecu),"%lX",(unsigned long)parsed.rows[i].ecu);
    if(!freezeEvent(KM_VALUE,job.request,kind,parsed.rows[i].raw,ecu,true)){++failures;break;}++total;
   }
  }
  state=total?(failures||!ready?KM_PARTIAL:KM_OK):failures?KM_ERROR:KM_EMPTY;
 }while(false);
 bool stopped=stopRequested.load(),cancelled=diagnosticCancel.load();diagnosing=false;diagnosticCancel=false;stopRequested=false;
 bool restored=connected()&&(synchronized||resync());if(restored)restored=control("ATH0")&&control("ATS0");
 stopRequested=stopped;diagnosticCancel=cancelled;running=resume&&restored&&!stopped;
 if(cancelled||stopped)state=KM_CANCELLED;else if(!restored)state=total?KM_PARTIAL:KM_ERROR;
 const char *message=state==KM_OK?"Leituras concluidas; confira as fontes.":state==KM_PARTIAL?"Consulta parcial. Confira MONITOR.":state==KM_EMPTY?"Sem dados por estes servicos.":state==KM_CANCELLED?"Consulta cancelada.":"Falha na consulta. Confira MONITOR.";
 info(running?"Quilometragem concluida; leitura retomada.":"Quilometragem encerrada; leitura pausada.");
 freezeEvent(KM_FINISH,job.request,state,total,message,restored);
}

int main(){Job j={READ_KILOMETERS,77,0,0,false};
 for(unsigned p:{6U,7U,3U}){ObdReader o;o.protocol=p;events.clear();o.odometer(j);assert(events.back().type==KM_FINISH&&events.back().detail==KM_OK&&o.running&&!o.diagnosing);unsigned n=0,total=0,partial=0;for(auto&e:events){assert(e.at==77);if(e.type==KM_VALUE){++n;if(kilometerTotal(e.detail))++total;else++partial;}}assert(n==(p==3?4:5)&&partial==2&&total==(p==3?2:3));if(p==3)for(auto&cmd:o.tx)assert(cmd!="22F4A6");for(auto&cmd:o.tx)assert(cmd.rfind("AT",0)==0||cmd=="01A6"||cmd=="22F4A6"||cmd=="0131"||cmd=="0121");assert(o.tx[o.tx.size()-2]=="ATH0"&&o.tx.back()=="ATS0");}
 for(unsigned fixture:{1U,2U,3U,5U,6U}){ObdReader o;o.fixture=fixture;events.clear();o.odometer(j);unsigned expected=fixture==1?KM_EMPTY:fixture==2?KM_CANCELLED:fixture==6?KM_ERROR:KM_PARTIAL;assert(events.back().detail==expected);if(fixture==5||fixture==6)assert(!o.running);}
 {ObdReader o;o.running=false;events.clear();o.odometer(j);assert(events.back().detail==KM_OK&&!o.running);}
 std::cout<<"PASS: leitor real de KM CAN 11/29 e legado; A6/F4A6/31/21, por ECU, sem limpar/reprogramar, cancelamento, timeouts, vazio, restauro e estado anterior.\n";
}
