#include <string>
#include <vector>
#include <fstream>
#include <cassert>
#include <iostream>
#include <algorithm>
#include "../firmware/NextionBluetooth/PcTelemetry.h"
#include "../firmware/NextionBluetooth/Signals.h"
#include "../firmware/NextionBluetooth/Product.h"
#include "../firmware/NextionBluetooth/DiagnosticLog.h"
uint32_t nowMs=1000;uint32_t millis(){return nowMs;}
class String {public:std::string s;String(const char*x=""):s(x){}String(std::string x):s(x){}String(unsigned x):s(std::to_string(x)){}bool startsWith(const char*x)const{return s.rfind(x,0)==0;}String substring(unsigned at)const{return s.substr(at);}int toInt()const{try{return std::stoi(s);}catch(...){return 0;}}bool operator==(const char*x)const{return s==x;}bool operator==(const String&x)const{return s==x.s;}const char*c_str()const{return s.c_str();}};
struct SerialMock {int writable=4096;std::vector<std::string> frames;int availableForWrite(){return writable;}size_t write(const uint8_t*p,size_t n){assert(n<640);frames.emplace_back((const char*)p,n);return n;}} Serial;
struct Reading {int32_t value=0;bool valid=false;uint32_t at=0;}readings[SIGNAL_COUNT];
std::atomic<bool> demoActive=false;
bool linkUp=true,obdReading=true;int activePage=3;uint32_t selectedSignals=3,pidKnown=ALL_SIGNAL_MASK,pidAvailable=ALL_SIGNAL_MASK;
uint32_t autoStartAt=0;int prepareCount=0,cancelCount=0,readCount=0,queuedClear=0;bool busy=false;const unsigned DTC_OK=1,CLEAR_DTC=2;void handle(const char*){++readCount;}void enqueue(unsigned job){assert(job==CLEAR_DTC);++queuedClear;}
struct ObdMock {void cancelDiagnostics(){++cancelCount;}void prepareStart(){++prepareCount;}void prepareDiagnostics(){++prepareCount;}unsigned responseMs(){return 44;}unsigned queryCount(){return 100;}unsigned failures(){return 0;}unsigned protocol(){return 6;}}obd;
struct Experience {unsigned shiftRpm=6000;}experience;Experience&currentExperience(){return experience;}
String peerName="TEST",obdStatus="Reading",dtcStatus="Snapshot";String profileTitle(){return "Road";}
const unsigned RACE_COUNT=5;
struct Record {uint32_t lastMs=9400,bestMs=9200,lastTrap10=1000,bestTrap10=1000,runs=3;};
struct Racing {bool ready=false,running=false,enabled=false,valid=true;uint32_t launchAt=0;Record records[5];}racing;
bool dtcBusy=false,dtcMilKnown=true,dtcMilOn=true;
struct Entry {uint16_t value=0;char ecu[9]="7E8";};struct Group {unsigned count=0,state=0;Entry entries[32];}dtcGroups[3];
String dtcDescription(unsigned){return "Falha de combustao";}
String pcUiObserved="1.1.3";struct UiCompat {int compatible=1;}uiSession;
#include "../firmware/NextionBluetooth/PcService.h"
#include "../firmware/NextionBluetooth/DiagnosticLog.cpp"
void tick(unsigned duration){for(unsigned i=0;i<duration;i+=2){nowMs+=2;pcTick();}}
int main(int argc,char**argv){
 PcLink::Packet escaped;escaped.json("a\"b\\c\n\r\t\x01");assert(std::string(escaped.data)=="\"a\\\"b\\\\c\\n\\r\\t\\u0001\"");PcLink::Packet longPacket;longPacket.put(std::string(700,'x').c_str());assert(!longPacket.good);
 PcLink::SampleQueue queue;for(unsigned i=0;i<300;++i)queue.push({i,(int)i,0,1,0});assert(queue.count==256&&queue.dropped==44&&queue.peek(0).at==44);queue.pop(500);assert(!queue.count);
 PcLink::Budget budget;budget.at=0xfffffff0;budget.tokens=0;budget.refill(0x20);assert(budget.tokens==432);assert(!budget.take(433)&&budget.take(432));
 char log[64];uint32_t seq,lost;diagnosticLog.write("OBD","RX 41 0C");assert(diagnosticLog.nextAfter(0,log,seq,lost)&&!lost&&std::string(log).find("41 0C")!=std::string::npos);
 for(unsigned i=0;i<120;++i)diagnosticLog.format("TEST","row %u",i);assert(diagnosticLog.nextAfter(1,log,seq,lost)&&lost==24&&seq==26);
 readings[0]={870,true,1000};readings[1]={0,true,1000};readings[7]={90,true,1000};dtcGroups[0].count=1;dtcGroups[0].entries[0].value=0x0300;
 assert(!pcCommand("DIAG"));assert(pcCommand("PC:BAD"));assert(!PcLink::active);pcCommand("PC:HELLO");assert(PcLink::active);tick(2000);assert(PcService::meta==31);assert(!Serial.frames.empty());
 unsigned seqBefore=PcService::seq;Serial.writable=0;pcSample(0,1000,true,nowMs);unsigned queued=PcService::samples.count;tick(250);assert(PcService::seq==seqBefore&&PcService::samples.count==queued);Serial.writable=4096;tick(300);assert(PcService::samples.count<queued);
 // Interromper uma transferencia DTC deve permitir reenvio do mesmo resultado.
 PcService::diagHash=0;PcService::diagGroup=-2;while(!PcService::diagnostics())tick(20);assert(PcService::diagGroup==0);dtcBusy=true;assert(!PcService::diagnostics()&&PcService::diagGroup==-2);dtcBusy=false;while(!PcService::diagnostics())tick(20);assert(PcService::diagGroup==0);tick(500);
 // Coexistencia: nenhuma alteracao na selecao, leitura, link, pagina ou perfil.
 assert(linkUp&&obdReading&&activePage==3&&selectedSignals==3&&peerName=="TEST");
 pcCommand("PC:RATE:20");assert(PcService::interval==20);pcCommand("PC:RATE:0");assert(PcService::interval==20);
 unsigned before=Serial.frames.size();tick(8500);assert(!PcLink::active);tick(50);assert(Serial.frames.size()>before);unsigned stopped=Serial.frames.size();tick(50);assert(Serial.frames.size()==stopped);
 pcCommand("PC:HELLO");tick(1200);pcCommand("PC:BYE");assert(!PcLink::active);assert(linkUp&&obdReading);
 pcCommand("PC:DTC:CLEAR:CONFIRM");assert(queuedClear==0);
 pcCommand("PC:HELLO");linkUp=false;pcCommand("PC:DTC:CLEAR:CONFIRM");assert(queuedClear==0);linkUp=true;busy=true;pcCommand("PC:DTC:CLEAR:CONFIRM");assert(queuedClear==0);busy=false;dtcBusy=true;pcCommand("PC:DTC:CLEAR:CONFIRM");assert(queuedClear==0);dtcBusy=false;
 pcCommand("PC:DTC:READ");assert(readCount==1);pcCommand("PC:DTC:CANCEL");assert(cancelCount==1);pcCommand("PC:DTC:CLEAR:CONFIRM");assert(queuedClear==1&&dtcBusy&&prepareCount==2);dtcBusy=false;pcCommand("PC:BYE");
 std::ofstream out(argc>1?argv[1]:"firmware_frames.jsonl");for(auto&s:Serial.frames)out<<s;
 std::cout<<"PASS packet escapes/bounds, FIFO overflow, budget rollover, real DiagnosticLog gaps, real PcService lease/backpressure/DTC restart/coexistence. Frames="<<Serial.frames.size()<<"\n";
}
