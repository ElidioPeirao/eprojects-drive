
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


std::atomic<bool>busy{false},demoActive{false},demoRequested{false};bool linkUp=true,dirty=false,kilometerOpen=true,kilometerBusy=false,kilometerPainted=false,kilometerPartial=false,kilometerSimulated=false;
KilometerRow kilometerRows[KM_MAX_ROWS]={};unsigned kilometerCount=0,kilometerPage=0,kilometerState=KM_UNREAD;uint32_t kilometerRequest=0,autoStartAt=0,alertLastDataAt=0;bool alertExpected=false;
String kilometerShown[14],kilometerStatus="";void*jobs=(void*)1;bool accept=true;unsigned queued=0;Job sent={};
int xQueueSend(void*,const Job*j,unsigned){if(!accept)return 0;sent=*j;++queued;return 1;}
struct Obd{unsigned cancelled=0;void cancelDiagnostics(){++cancelled;}void prepareStart(){}void prepareDiagnostics(){}}obd;
UiSession uiSession={};int activePage=13;std::vector<std::string>commands;unsigned bytes=0;
void command(const String&s){commands.push_back(s.s);bytes+=s.length()+3;}
void indicatorText(unsigned x,unsigned y,unsigned w,unsigned h,const String&s,uint16_t c=65535,uint16_t bg=UI_CARD){assert(x+w<=480&&y+h<=320);command("xstr "+String(x)+","+String(y)+","+String(w)+","+String(h)+",0,"+String(c)+","+String(bg)+",1,1,1,\""+s.s.substr(0,38)+"\"");}
void navigate(const String&,int page){activePage=page;kilometerOpen=false;}
#include "../firmware/NextionBluetooth/OdometerUi.h"
void consumeKilometers(const Event&e){
      if(e.at!=kilometerRequest||kilometerSimulated)return;
      if(e.type==KM_BEGIN){kilometerState=KM_READING;kilometerStatus=e.text;}
      else if(e.type==KM_VALUE){if(e.valid&&e.detail<4&&kilometerCount<KM_MAX_ROWS){char *end=nullptr;uint32_t ecu=strtoul(e.text,&end,16);if(end!=e.text&&*end==0)kilometerRows[kilometerCount++]={ecu,e.number,(uint8_t)e.detail};}}
      else{kilometerBusy=false;kilometerState=e.detail;kilometerStatus=e.text;if(e.detail==KM_CANCELLED||e.detail==KM_ERROR)kilometerCount=0;alertLastDataAt=millis();alertExpected=false;}
      if(kilometerOpen)dirty=true;
}

bool has(const char*s){for(auto&c:commands)if(c.find(s)!=std::string::npos)return true;return false;}
void frame(const char*label){resetKilometerPaint();commands.clear();bytes=0;renderKilometers();assert(bytes<3000);std::cout<<"FRAME "<<label<<"\n";for(auto&c:commands)std::cout<<c<<"\n";commands.clear();renderKilometers();assert(commands.empty());}
int main(){uiSession.compatible=1;uiSession.active=13;uiSession.token=1;startKilometers();assert(kilometerBusy&&busy&&queued==1&&sent.type==READ_KILOMETERS);
 Event old={KM_VALUE,kilometerRequest-1,KM_OBD_TOTAL,999,true,{}};strcpy(old.text,"7E8");consumeKilometers(old);assert(kilometerCount==0);old.at=kilometerRequest;old.number=1234567;consumeKilometers(old);assert(kilometerCount==1);
 old.detail=KM_SINCE_CLEAR;old.number=240;consumeKilometers(old);old.detail=KM_WITH_MIL;old.number=0;consumeKilometers(old);old.detail=KM_OBD_TOTAL;old.number=1234560;strcpy(old.text,"7E9");consumeKilometers(old);
 Event end={KM_FINISH,kilometerRequest,KM_OK,4,true,{}};strcpy(end.text,"Leituras concluidas; confira as fontes.");consumeKilometers(end);busy=false;frame("TOTAL");assert(kilometerCount==4);renderKilometers();commands.clear();kilometerPartial=true;frame("PARCIAL");
 commands.clear();kilometerPartial=false;resetKilometerPaint();renderKilometers();assert(has("123456,7 km")&&!has("240 km"));commands.clear();kilometerPartial=true;renderKilometers();assert(has("240 km")&&has("0 km")&&!has("123456,7 km"));
 kilometerTap(270,230);assert(!kilometerPartial);kilometerTap(390,230);assert(kilometerPage==1);renderKilometers();assert(kilometerPage==0);
 kilometerBusy=true;kilometerTap(30,230);assert(obd.cancelled==1);kilometerTap(150,230);assert(!kilometerOpen&&obd.cancelled==2);
 kilometerBusy=false;busy=false;demoActive=true;kilometerOpen=true;startKilometers();assert(kilometerSimulated&&kilometerCount==4&&queued==1);Event real={KM_VALUE,kilometerRequest,KM_OBD_TOTAL,1,true,{}};strcpy(real.text,"7E8");consumeKilometers(real);assert(kilometerCount==4);
 demoActive=false;invalidateKilometers();assert(kilometerCount==0&&!kilometerOpen);kilometerOpen=true;accept=false;startKilometers();assert(!busy&&!kilometerBusy&&kilometerState==KM_ERROR);
 kilometerBusy=true;busy=true;finishKilometersIfIdle();busy=false;finishKilometersIfIdle();assert(kilometerBusy);clockMs+=1000;finishKilometersIfIdle();assert(!kilometerBusy&&kilometerCount==0);
 std::cout<<"PASS: UI real e eventos de KM; total/parcial separados, fontes/zeros/decimais, cache sem piscada, requests antigos, simulacao, cancelar/voltar e fila.\n";
}
