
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


bool ObdReader::freezeEvent(EventType type,uint32_t request,unsigned detail,uint32_t number,const char *message,bool valid){
 Event e={};e.type=type;e.at=request;e.detail=detail;e.number=number;e.valid=valid;snprintf(e.text,sizeof(e.text),"%s",message);
 return queue&&xQueueSend(queue,&e,pdMS_TO_TICKS(300))==pdTRUE;
}
void ObdReader::freezeFrame(const Job &job){
 const bool resume=running;String reply;unsigned result=FF_ERROR,headers=0,missing=0,success=0;
 uint32_t owner=job.ecu,began=millis(),validValues=0,eventOdometer=0;bool haveOdometer=false;int32_t values[FF_FIELD_COUNT]={};uint16_t other=0;bool ready=false,restored=false;
 freezeEvent(FF_BEGIN,job.request,0,0,"Consultando registro da ECU...");
 auto control=[&](const char *cmd)->bool{if(!read(cmd,reply,2000))return false;String s=reply;s.trim();s.toUpperCase();return s.indexOf("OK")>=0&&s.indexOf('?')<0&&s.indexOf("ERROR")<0;};
 do{
  if(!connected()||diagnosticCancel||stopRequested){result=diagnosticCancel||stopRequested?FF_CANCELLED:FF_ERROR;break;}
  if(!running&&!start())break;
  running=false;diagnosing=true;info("Consultando Freeze Frame; painel retoma ao concluir.");
  if(!read("ATDPN",reply,2000))break;
  unsigned protocol=dtcProtocol(reply.c_str());if(!protocol)break;
  headers=protocol>=6&&protocol<=9?(protocol==7||protocol==9?8:3):6;
  ready=control("ATS1");
  if(headers!=6)ready=ready&&control("ATD0")&&control("ATCAF1");
  ready=ready&&control("ATH1");if(!ready)break;
  FreezeReply parsed={};
  if(!read("020200",reply,5000))break;
  freezeParse(reply.c_str(),headers,2,0,2,job.ecuKnown,job.ecu,&parsed);
  result=freezeOwner(&parsed,job.dtc,&owner,&other);if(result!=FF_OK)break;
  result=FF_ERROR;
  uint32_t maps[3]={};unsigned known=0;
  // Mode 02 has its own support maps; do not borrow Mode 01 capabilities.
  for(unsigned block=0;block<3&&!diagnosticCancel&&!stopRequested;++block){
   if(block&&(known&(1U<<(block-1)))&&!(maps[block-1]&1)){for(unsigned j=block;j<3;++j)known|=1U<<j;break;}
   char cmd[10];snprintf(cmd,sizeof(cmd),"02%02X00",block*32);
   if(!read(cmd,reply,2000)){if(!synchronized&&!resync()){ready=false;break;}continue;}
   freezeParse(reply.c_str(),headers,block*32,0,4,1,owner,&parsed);uint32_t raw=0;
   if(freezeRaw(&parsed,&raw)){maps[block]=raw;known|=1U<<block;}
  }
  if(!ready)break;
  unsigned consecutive=0;
  for(unsigned field=0;field<FF_FIELD_COUNT;++field){
   if(diagnosticCancel||stopRequested||!connected())break;
   if(millis()-began>35000){missing+=FF_FIELD_COUNT-field;break;}
   const SignalDef *def=&SIGNALS[FF_SIGNALS[field]];unsigned block=def->pid/32,bit=32-def->pid%32;
   if((known&(1U<<block))&&!(maps[block]&(1UL<<bit))){++missing;continue;}
   char cmd[10];snprintf(cmd,sizeof(cmd),"02%02X00",def->pid);uint32_t raw=0;
   bool ok=read(cmd,reply,2500);
   if(ok){freezeParse(reply.c_str(),headers,def->pid,0,def->bytes,1,owner,&parsed);ok=freezeRaw(&parsed,&raw);}
   if(ok){
    values[field]=freezeValue(field,raw);validValues|=1UL<<field;
    ++success;consecutive=0;
   }else{
    ++missing;++consecutive;
    if(!synchronized&&!resync()){ready=false;break;}
    if(consecutive>=3){missing+=FF_FIELD_COUNT-field-1;break;}
   }
  }
  if(diagnosticCancel||stopRequested||!connected()){result=diagnosticCancel||stopRequested?FF_CANCELLED:FF_ERROR;break;}
  if(!ready){result=FF_ERROR;break;}
  // Optional odometer AT THE EVENT, never borrowed from the current odometer.
  if(millis()-began<35000&&read("02A600",reply,2500)){
   freezeParse(reply.c_str(),headers,0xa6,0,4,1,owner,&parsed);haveOdometer=freezeRaw(&parsed,&eventOdometer);
  }
  if(!synchronized&&!resync()){result=FF_ERROR;break;}
  if(diagnosticCancel||stopRequested){result=FF_CANCELLED;break;}
  // Detect replacement/removal of the stored snapshot while querying it.
  if(!read("020200",reply,2500)){result=FF_ERROR;break;}
  freezeParse(reply.c_str(),headers,2,0,2,1,owner,&parsed);uint32_t finalCode=0;
  if(!freezeRaw(&parsed,&finalCode)||finalCode!=job.dtc){result=FF_CHANGED;break;}
  result=success?(missing?FF_PARTIAL:FF_OK):FF_EMPTY;
  if(haveOdometer&&!freezeEvent(FF_MILEAGE,job.request,0,eventOdometer,"",true)){result=FF_ERROR;break;}
  // Publish only after the owner was revalidated; cancelled/replaced records never reach the UI.
  for(unsigned field=0;field<FF_FIELD_COUNT;++field)if(validValues&(1UL<<field)){
   if(!freezeEvent(FF_VALUE,job.request,field,(uint32_t)values[field],"",true)){result=FF_ERROR;break;}
  }
 }while(false);
 bool stopped=stopRequested.load(),cancelled=diagnosticCancel.load();
 // Cancellation only affects the query; restore live formatting before releasing UART.
 diagnosing=false;diagnosticCancel=false;stopRequested=false;
 restored=connected()&&(synchronized||resync());
 if(restored)restored=control("ATH0")&&control("ATS0");
 stopRequested=stopped;diagnosticCancel=cancelled;
 running=resume&&restored&&!stopped;
 if(cancelled||stopped)result=FF_CANCELLED;
 if(!restored&&result!=FF_CANCELLED)result=FF_ERROR;
 info(running?"Freeze Frame concluido; leitura retomada.":"Freeze Frame encerrado; leitura pausada.");
 char message[96];
 switch(result){
  case FF_OK:snprintf(message,sizeof(message),"Dados gravados pela ECU / frame 00");break;
  case FF_PARTIAL:snprintf(message,sizeof(message),"Registro parcial: %u de %u valores",success,FF_FIELD_COUNT);break;
  case FF_OTHER_DTC:{char code[6];dtcFormat(other,code);snprintf(message,sizeof(message),"Frame 00 pertence a %s, outra falha.",code);break;}
  case FF_AMBIGUOUS:snprintf(message,sizeof(message),"Mais de uma ECU: origem ambigua.");break;
  case FF_UNSUPPORTED:snprintf(message,sizeof(message),"Servico Freeze Frame nao suportado.");break;
  case FF_CANCELLED:snprintf(message,sizeof(message),"Consulta cancelada.");break;
  case FF_CHANGED:snprintf(message,sizeof(message),"Registro mudou. Consulte novamente.");break;
  case FF_EMPTY:snprintf(message,sizeof(message),"Sem registro disponivel para esta falha.");break;
  default:snprintf(message,sizeof(message),"Consulta incompleta. Confira MONITOR.");break;
 }
 diagnosticLog.format("FREEZE","%s / %u valores / ECU %lX",message,success,(unsigned long)owner);
 freezeEvent(FF_FINISH,job.request,result,owner,message,restored);
}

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
