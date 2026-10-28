from pathlib import Path
import subprocess,os,json,re
r=Path(__file__).resolve().parent.parent;t=r/'testes';fw=r/'firmware/NextionBluetooth'
s=(fw/'NextionBluetooth.ino').read_text(encoding='utf-8');ob=(fw/'ObdReader.cpp').read_text(encoding='utf-8')
def func(source,name):
 a=re.search(r'(?:void|bool) '+re.escape(name)+r'\([^;{]*\)\s*\{',source).start();return source[a:source.index('\n}\n',a)+3]
common=r'''
#include <string>
#include <vector>
#include <atomic>
#include <cassert>
#include <iostream>
#include <algorithm>
#include <cstring>
#include "../firmware/NextionBluetooth/Types.h"
'''.replace('#include "../firmware/NextionBluetooth/Types.h"','''enum EventType {DTC_CLEAR_FINISH};''')+r'''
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
'''
obd=common+r'''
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
'''+func(ob,'ObdReader::clearFaults')+func(ob,'ObdReader::timedRead')+r'''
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
'''
ui=common+r'''
#include "../firmware/NextionBluetooth/UiSession.h"
int activePage=13;bool dtcBusy=false,dtcMilKnown=true,dtcMilOn=false,dtcClearModal=false,dtcModalPainted=false;
struct Entry{unsigned value;char ecu[12];};struct Group{Entry entries[64]={};unsigned count=0,state=DTC_OK;}dtcGroups[3];
unsigned dtcTab=0,dtcPage=0,dtcSelected=0;String dtcStatus="Concluido",dtcShown[24];int dtcTabShown=-1;
BootReconnect bootReconnect={};UiSession uiSession={};
const char*dtcStateLabel(unsigned){return "Consulta concluida";}String dtcDescription(unsigned){return "Defeito registrado";}
std::vector<std::string>commands;
uint16_t themeAccent(){return UI_ACCENT;}
void command(const String&s){commands.push_back(s.s);}void text(const char*n,const String&s,unsigned){command(String(n)+".txt=\""+s+"\"");}
String safeText(const String&v,unsigned n){return v.s.substr(0,n);}
bool dirty=false,demoActive=false,linkUp=true,busy=false,kilometerOpen=false;void kilometerTap(int,int){}void startKilometers(){}unsigned autoStartAt=0,queued=0;
struct ObdMock{void prepareStart(){}void prepareDiagnostics(){}}obd;
enum JobType{CLEAR_DTC};void enqueue(JobType){++queued;busy=true;}
void navigate(const String&,int p){activePage=p;dtcClearModal=false;dtcModalPainted=false;}
'''+func(s,'indicatorText')+func(s,'dtcText')+func(s,'renderDtcDesign')+func(s,'renderLoading')+func(s,'renderDtcModal')+func(s,'diagnosticTap')+r'''
int main(){
 for(auto&x:dtcShown)x="\x01";renderDtcDesign();assert(commands.size()>20);auto first=commands;commands.clear();
 for(int i=0;i<100;++i)renderDtcDesign();assert(commands.empty());
 dtcStatus="Novo resultado";renderDtcDesign();assert(commands.size()==2&&commands[0].find("tStatus.txt=")==0);commands.clear();
 dtcGroups[0].count=1;dtcGroups[0].entries[0].value=0x0300;renderDtcDesign();assert(commands.size()==5);for(auto&x:commands)assert(x.find("fill ")==std::string::npos);commands.clear();
 activePage=14;for(auto&x:dtcShown)x="\x01";renderDtcDesign();assert(commands.size()==9);commands.clear();renderDtcDesign();assert(commands.empty());
 renderDtcModal();assert(commands.size()>=10&&commands[0]=="tsw 255,0");commands.clear();renderDtcModal();assert(commands.empty());
 renderLoading();assert(commands.size()>=7&&commands[0]=="tsw 255,0");commands.clear();renderLoading();assert(commands.empty());
 activePage=13;uiSession.compatible=1;uiSession.active=13;uiSession.token=1;
 diagnosticTap(30,50);assert(dtcClearModal&&!queued);diagnosticTap(300,170);assert(dtcClearModal&&!queued);
 diagnosticTap(30,230);assert(!dtcClearModal&&!queued);
 diagnosticTap(30,50);diagnosticTap(300,230);assert(queued==1&&dtcBusy&&!dtcClearModal);
 dtcBusy=false;busy=false;demoActive=true;dtcGroups[0].count=1;dtcGroups[2].count=1;
 diagnosticTap(30,50);diagnosticTap(300,230);assert(queued==1&&!dtcGroups[0].count&&dtcGroups[2].count==1);
 demoActive=false;linkUp=false;diagnosticTap(30,50);diagnosticTap(300,230);assert(queued==1);
 std::cout<<"PASS: renderizadores reais; 100 redesenhos sem escrita repetida; alteracao de status e uma linha sem repintar abas; detalhe, confirmacao e load sem redesenho continuo.\n";
}
'''
env=os.environ.copy();env['PATH']=r'C:\msys64\ucrt64\bin;'+env['PATH'];results={}
for name,source in [('obd_actual_1_0_18',obd),('diagnostic_ui_actual_1_0_18',ui)]:
 p=t/(name+'.cpp');p.write_text(source,encoding='utf-8')
 run=subprocess.run([r'C:\msys64\ucrt64\bin\g++.exe','-std=c++17','-O2',str(p),'-o',str(p.with_suffix('.exe'))],capture_output=True,text=True,env=env);assert run.returncode==0,run.stderr
 run=subprocess.run([str(p.with_suffix('.exe'))],capture_output=True,text=True,env=env);assert run.returncode==0,run.stdout+run.stderr
 print(run.stdout.strip());(t/(name+'.log')).write_text(run.stdout,encoding='utf-8');results[name]='PASS'
# The new DTC action is coordinate driven; old native actions remain behind a modal guard.
assert 'if(page==13||page==14)wire("sendxy=1");' in s
assert s.index(' if(dtcClearModal)return;')<s.index(' if(line=="DTC:READ")')
assert 'sensorReadyMask(&backoff,millis())' in ob
assert 'racingMode.load()&&metricProtocol' not in func(ob,'ObdReader::timedRead')
(t/'diagnostico_1_0_18.json').write_text(json.dumps(results,indent=2),encoding='utf-8')
