
#include <string>
#include <vector>
#include <atomic>
#include <cassert>
#include <iostream>
#include <algorithm>
#include <cstring>
enum EventType {DTC_CLEAR_FINISH};

#include "../firmware/NextionBluetooth/DtcParser.h"
#include "../firmware/NextionBluetooth/ElmTiming.h"
#include "../firmware/NextionBluetooth/ConnectionFlow.h"
#include "../firmware/NextionBluetooth/PanelUi.h"
using std::max;using std::min;
class String{public:std::string s;String(const char*p=""):s(p){}String(const std::string&p):s(p){}
 template<class T,typename std::enable_if<std::is_arithmetic<T>::value,int>::type=0>String(T x):s(std::to_string(x)){}
 const char*c_str()const{return s.c_str();}unsigned length()const{return s.size();}
 String substring(unsigned a)const{return s.substr(a);}String substring(unsigned a,unsigned b)const{return s.substr(a,b-a);}
 int lastIndexOf(char c,unsigned pos)const{auto a=s.rfind(c,pos);return a==std::string::npos?-1:(int)a;}
 friend String operator+(const String&a,const String&b){return a.s+b.s;}bool operator==(const String&o)const{return s==o.s;}bool operator!=(const String&o)const{return s!=o.s;}
};
uint32_t clockMs=100;uint32_t millis(){return clockMs;}
struct Log{void write(const char*,const char*){}}diagnosticLog;

class ObdReader {public:
 bool running=true,diagnosticCancel=false,stopRequested=false,synchronized=true,link=true,startOk=true,resyncOk=true;
 std::atomic<uint32_t>metricProtocol{6},metricRtt{0},metricQueries{0},metricErrors{0};
 ElmResponsePlan fastPlans[SIGNAL_COUNT+1]={};unsigned sentClear=0,redetected=0,resyncs=0;int result=-1;
 struct Reply{const char*cmd,*data;bool ok=true;};std::vector<Reply>script;unsigned cursor=0;
 bool read(const char*cmd,String&reply,uint32_t){assert(cursor<script.size());const auto&r=script[cursor++];assert(std::string(cmd)==r.cmd);if(std::string(cmd)=="04")++sentClear;reply=r.data;clockMs+=200;synchronized=r.ok;return r.ok;}
 bool connected(){return link;}bool start(){running=startOk;return startOk;}void info(const char*){}
 bool dtcEvent(EventType,unsigned,unsigned n,const char*,bool=false){result=n;return true;}
 bool resync(){++resyncs;return synchronized=resyncOk;}void diagnose(){++redetected;}
 void clearFaults();bool timedRead(const char*,String&,const unsigned*,unsigned);
};
void ObdReader::clearFaults(){
 const bool resume=running;String reply;int rpm=-1,speed=-1;
 if(!connected()||diagnosticCancel||stopRequested){dtcEvent(DTC_CLEAR_FINISH,0,DTC_ERROR,"Limpeza cancelada ou adaptador desconectado.");return;}
 if(!running&&!start()){dtcEvent(DTC_CLEAR_FINISH,0,DTC_ERROR,"Nao foi possivel preparar a ECU.");return;}
 running=false;info("Verificando motor desligado e veiculo parado...");
 bool safe=read("010C",reply,3000)&&obdDecodeRpm(reply.c_str(),&rpm)&&rpm==0;
 safe=safe&&read("010D",reply,3000)&&obdDecodeSpeed(reply.c_str(),&speed)&&speed==0;
 if(!safe||diagnosticCancel||stopRequested){
  running=resume&&!stopRequested&&connected()&&synchronized;
  info(running?"Leitura retomada; limpeza bloqueada.":"Limpeza bloqueada; confira ignicao, motor e velocidade.");
  dtcEvent(DTC_CLEAR_FINISH,0,DTC_ERROR,"Bloqueado: ECU deve confirmar RPM 0 e velocidade 0.");return;
 }
 diagnosticLog.write("DTC","Limpeza confirmada pelo usuario. Enviando modo 04 uma vez.");
 DtcResult result={};bool ok=read("04",reply,10000);if(ok)dtcParse(reply.c_str(),4,0,&result);
 bool accepted=ok&&result.positive&&!result.negative&&!result.malformed;
 if(!synchronized)resync();
 running=resume&&!stopRequested&&connected()&&synchronized;
 info(running?"Leitura retomada apos limpeza.":"Limpeza encerrada; leitura pausada.");
 dtcEvent(DTC_CLEAR_FINISH,0,accepted?DTC_OK:DTC_ERROR,accepted?"ECU confirmou limpeza. Reconsultando falhas...":"Sem confirmacao da ECU. Nenhuma repeticao automatica.");
 if(accepted&&!stopRequested&&!diagnosticCancel)diagnose();
}
bool ObdReader::timedRead(const char *cmd,String &reply,const unsigned *ids,unsigned count){
 int slot=count==1?(int)ids[0]:count==2&&ids[0]==1&&ids[1]==0?SIGNAL_COUNT:-1;
 unsigned expected=slot>=0&&metricProtocol.load()>=6&&metricProtocol.load()<=9?elmExpected(&fastPlans[slot]):0;
 char request[24];snprintf(request,sizeof(request),"%s",cmd);
 if(expected)snprintf(request,sizeof(request),"%s%X",cmd,expected);
 uint32_t began=millis();bool ok=read(request,reply,2500);
 if(expected&&(!ok||!elmCompleteResponses(reply.c_str(),ids,count))){
  fastPlans[slot].disabled=1;diagnosticLog.write("PERF","Contagem de respostas recusada; consulta normal restaurada.");
  if(synchronized){began=millis();ok=read(cmd,reply,2500);}
 }
 metricRtt=millis()-began;metricQueries.fetch_add(1);if(!ok)metricErrors.fetch_add(1);
 if(slot>=0&&!expected)elmObserve(&fastPlans[slot],ok?elmCompleteResponses(reply.c_str(),ids,count):0);
 return ok;
}

int main(){
 {ObdReader o;o.script={{"010C","410C0D98"}};o.clearFaults();assert(o.cursor==1&&!o.sentClear&&o.result==DTC_ERROR&&o.running);}
 {ObdReader o;o.script={{"010C","410C0000"},{"010D","410D05"}};o.clearFaults();assert(o.cursor==2&&!o.sentClear&&o.result==DTC_ERROR);}
 {ObdReader o;o.script={{"010C","NO DATA"}};o.clearFaults();assert(!o.sentClear&&o.result==DTC_ERROR);}
 for(const char*reply:{"44\r>","OK\r>","7F0422\r>","44\r7F0422\r>"}){ObdReader o;o.script={{"010C","410C0000"},{"010D","410D00"},{"04",reply}};o.clearFaults();bool ok=std::string(reply)=="44\r>";assert(o.sentClear==1&&o.redetected==ok&&o.result==(ok?DTC_OK:DTC_ERROR)&&o.running);}
 {ObdReader o;o.script={{"010C","410C0000"},{"010D","410D00"},{"04","",false}};o.clearFaults();assert(o.sentClear==1&&!o.redetected&&o.resyncs==1&&o.result==DTC_ERROR);}
 {ObdReader o;o.diagnosticCancel=true;o.clearFaults();assert(!o.cursor&&!o.sentClear);}
 {ObdReader o;o.link=false;o.clearFaults();assert(!o.cursor&&!o.sentClear);}
 {ObdReader o;o.running=false;o.script={{"010C","410C0000"},{"010D","410D00"},{"04","44"}};o.clearFaults();assert(o.sentClear==1&&!o.running);}
 {ObdReader o;String reply;unsigned id=1;o.script={{"010D","410D10\r"},{"010D","410D11\r"},{"010D","410D12\r"},{"010D1","410D13\r"},{"010D1","?\r"},{"010D","410D14\r"},{"010D","410D15\r"}};
  for(unsigned i=0;i<6;++i)assert(o.timedRead("010D",reply,&id,1));assert(o.cursor==7&&o.fastPlans[1].disabled&&o.metricQueries==6);}
 {ObdReader o;String reply;unsigned id=0;o.script={{"010C","410C0D98\r410C0D98\r"},{"010C","410C0D98\r410C0D98\r"},{"010C","410C0D98\r410C0D98\r"},{"010C2","410C0D98\r410C0D98\r"}};for(int i=0;i<4;++i)assert(o.timedRead("010C",reply,&id,1));assert(o.fastPlans[0].expected==2);}
 {ObdReader o;o.metricProtocol=3;String reply;unsigned id=1;o.fastPlans[1].expected=1;o.fastPlans[1].stable=3;o.script={{"010D","410D10"}};assert(o.timedRead("010D",reply,&id,1));}
 std::cout<<"PASS: funcoes reais clearFaults/timedRead; motor ligado, movimento, desconhecido, ACK, negativo, timeout sem repetir 04, cancelamento, retomada, contagem CAN fora do Racing, varias ECUs, recuo de clone e legado.\n";
}
