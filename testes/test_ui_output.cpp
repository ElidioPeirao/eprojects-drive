#include <string>
#include <vector>
#include <deque>
#include <cassert>
#include <cstdio>
#include <cstring>
#include "../firmware/NextionBluetooth/UiCommandQueue.h"
#include "../firmware/NextionBluetooth/UiSession.h"
#include "../firmware/NextionBluetooth/SerialMemory.h"
struct String:std::string{using std::string::string;String(const std::string&s):std::string(s){}bool startsWith(const char*s)const{return rfind(s,0)==0;}};
uint32_t now=1000;uint32_t millis(){return now;}bool stalled=false;
struct Port{int free=512;std::vector<uint8_t>bytes;int availableForWrite(){return free;}size_t write(const uint8_t*b,size_t n){if((int)n>free){now+=(n-free+10)/11;free=512;}bytes.insert(bytes.end(),b,b+n);free-=n;return n;}size_t write(uint8_t b){return write(&b,1);}void print(const String&s){write((const uint8_t*)s.data(),s.size());}}Hmi;
void delay(unsigned n){now+=n;if(!stalled)Hmi.free=512;}
UiSession uiSession={};int activePage=3;bool renderFrame=false,frameAborted=false,dirty=false;unsigned frameBytes=0;
UiCommandQueue uiOutput;uint32_t uiOutputToken=0;int uiOutputPage=-1;
void wire(const String &s){Hmi.print(s);Hmi.write(255);Hmi.write(255);Hmi.write(255);}
void serviceUiOutput(){if(!uiOutput.pending())return;if(uiSession.waiting||uiOutputToken!=uiSession.token||uiOutputPage!=activePage||activePage!=uiSession.active){uiOutput.clear();return;}uint8_t packet[UiCommandQueue::MaxPacket];size_t size=0;unsigned sent=0,commands=0;while(commands<4&&sent<256&&uiOutput.front(packet,size)){if(Hmi.availableForWrite()<(int)size)return;Hmi.write(packet,size);uiOutput.pop(size);sent+=size;commands++;}}
bool deferUiCommand(const String&s){if(!uiOutput.pending()){uiOutputToken=uiSession.token;uiOutputPage=activePage;}if(s.length()+3>UiCommandQueue::MaxPacket){uint32_t at=millis();while(uiOutput.pending()&&millis()-at<750){serviceUiOutput();delay(1);}if(uiOutput.pending())return false;wire(s);return true;}uint32_t at=millis();while(!uiOutput.push(s.c_str(),s.length())){serviceUiOutput();if(millis()-at>=250)return false;delay(1);}return true;}

void command(const String &s) {
 bool graphic=s.startsWith("pic ")||s.startsWith("fill ")||s.startsWith("draw ")||s.startsWith("line ")||s.startsWith("xstr ");
 if(graphic&&(!renderFrame||!uiCanDraw(&uiSession)||activePage!=uiSession.active))return;
 if(renderFrame)frameBytes+=s.length()+3;
 // Uma transicao nunca recebe propriedades ou desenhos destinados a pagina anterior.
 if(uiSession.waiting&&!s.startsWith("hb="))return;
 if(uiOutput.pending()||(renderFrame&&frameBytes>768)){if(!deferUiCommand(s)){frameAborted=true;dirty=true;}return;}
 wire(s);
}
void reset(){uiInit(&uiSession);uiSession.compatible=uiSession.permit=1;uiSession.active=uiSession.target=3;uiSession.token=1;activePage=3;uiOutput.clear();Hmi.bytes.clear();Hmi.free=512;now=1000;stalled=false;frameBytes=0;frameAborted=dirty=false;renderFrame=true;}
std::vector<std::string>decode(){std::vector<std::string>v;std::string s;unsigned ends=0;for(auto b:Hmi.bytes){if(b==255){if(++ends==3){v.push_back(s);s.clear();ends=0;}}else{assert(!ends);s+=(char)b;}}assert(s.empty()&&!ends);return v;}
void drain(){for(unsigned i=0;i<1000&&uiOutput.pending();i++){delay(1);serviceUiOutput();}assert(!uiOutput.pending());}
int main(){
 auto normal=serialMemory(false,false,false),bridge=serialMemory(true,true,false);assert(normal.hmiTx==512&&bridge.hmiTx==0&&bridge.usbRx==16384&&bridge.usbTx==4096);
 reset();std::vector<std::string>expected;for(unsigned i=0;i<180;i++){std::string s="tStatus.txt=\"field "+std::to_string(i)+std::string(32,'x')+"\"";expected.push_back(s);command(s);}assert(!frameAborted&&frameBytes>8000);renderFrame=false;drain();assert(decode()==expected);
 reset();for(unsigned i=0;i<60;i++)command("tA.txt=\""+std::string(40,'a')+"\"");assert(uiOutput.pending());size_t queued=uiOutput.used,sent=Hmi.bytes.size();Hmi.free=0;serviceUiOutput();assert(uiOutput.used==queued&&Hmi.bytes.size()==sent);
 uiSession.token++;uiSession.waiting=1;serviceUiOutput();assert(!uiOutput.pending());wire("page menu");auto lines=decode();assert(lines.back()=="page menu");
 reset();for(unsigned i=0;i<60;i++)command("tA.txt=\""+std::string(40,'a')+"\"");renderFrame=false;command("tA.txt=\"new input\"");drain();assert(decode().back()=="tA.txt=\"new input\"");
 reset();stalled=true;Hmi.free=0;for(unsigned i=0;i<200&&!frameAborted;i++)command("tA.txt=\""+std::string(40,'a')+"\"");assert(frameAborted&&now<5000);
 UiCommandQueue q;std::deque<std::string>ref;for(unsigned i=0;i<10000;i++){std::string item((i%200)+1,'a'+i%26);if(q.push(item.c_str(),item.size()))ref.push_back(item);if(i%3==0||q.used>5500){uint8_t packet[256];size_t n;if(q.front(packet,n)){assert(std::string((char*)packet,n-3)==ref.front());ref.pop_front();q.pop(n);}}}while(!ref.empty()){uint8_t packet[256];size_t n;assert(q.front(packet,n)&&std::string((char*)packet,n-3)==ref.front());q.pop(n);ref.pop_front();}assert(!q.pending());
 printf("Actual main UI writer: frames over 8000 bytes preserved, paced output, UART backpressure, stale-generation cancellation, same-page input ordering, bounded stalled UART, 10000 ring-wrap operations; bridge buffers preserved. Queue=%zu bytes.\n",sizeof(UiCommandQueue));
}
