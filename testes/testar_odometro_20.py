from pathlib import Path
import subprocess,os,json
r=Path(__file__).resolve().parent.parent;t=r/'testes';fw=r/'firmware/NextionBluetooth';source=(fw/'NextionBluetooth.ino').read_text(encoding='utf-8')
prefix=(t/'freeze_reader_actual_1_0_19.cpp').read_text(encoding='utf-8').split('std::vector<Event>emitted;')[0]
prefix=prefix.replace('enum JobType{READ_FREEZE};','enum JobType{READ_FREEZE,READ_KILOMETERS};').replace('FF_FINISH,FF_MILEAGE};','FF_FINISH,FF_MILEAGE,KM_BEGIN,KM_VALUE,KM_FINISH};')
helper=(fw/'FreezeReader.cpp').read_text(encoding='utf-8').split('void ObdReader::freezeFrame')[0].replace('#include "ObdReader.h"','')
worker=prefix+r'''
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
'''+helper+(fw/'OdometerReader.cpp').read_text(encoding='utf-8').replace('#include "ObdReader.h"','')+r'''
int main(){Job j={READ_KILOMETERS,77,0,0,false};
 for(unsigned p:{6U,7U,3U}){ObdReader o;o.protocol=p;events.clear();o.odometer(j);assert(events.back().type==KM_FINISH&&events.back().detail==KM_OK&&o.running&&!o.diagnosing);unsigned n=0,total=0,partial=0;for(auto&e:events){assert(e.at==77);if(e.type==KM_VALUE){++n;if(kilometerTotal(e.detail))++total;else++partial;}}assert(n==(p==3?4:5)&&partial==2&&total==(p==3?2:3));if(p==3)for(auto&cmd:o.tx)assert(cmd!="22F4A6");for(auto&cmd:o.tx)assert(cmd.rfind("AT",0)==0||cmd=="01A6"||cmd=="22F4A6"||cmd=="0131"||cmd=="0121");assert(o.tx[o.tx.size()-2]=="ATH0"&&o.tx.back()=="ATS0");}
 for(unsigned fixture:{1U,2U,3U,5U,6U}){ObdReader o;o.fixture=fixture;events.clear();o.odometer(j);unsigned expected=fixture==1?KM_EMPTY:fixture==2?KM_CANCELLED:fixture==6?KM_ERROR:KM_PARTIAL;assert(events.back().detail==expected);if(fixture==5||fixture==6)assert(!o.running);}
 {ObdReader o;o.running=false;events.clear();o.odometer(j);assert(events.back().detail==KM_OK&&!o.running);}
 std::cout<<"PASS: leitor real de KM CAN 11/29 e legado; A6/F4A6/31/21, por ECU, sem limpar/reprogramar, cancelamento, timeouts, vazio, restauro e estado anterior.\n";
}
'''
ui=prefix+r'''
std::atomic<bool>busy{false},demoActive{false},demoRequested{false};bool linkUp=true,dirty=false,kilometerOpen=true,kilometerBusy=false,kilometerPainted=false,kilometerPartial=false,kilometerSimulated=false;
KilometerRow kilometerRows[KM_MAX_ROWS]={};unsigned kilometerCount=0,kilometerPage=0,kilometerState=KM_UNREAD;uint32_t kilometerRequest=0,autoStartAt=0,alertLastDataAt=0;bool alertExpected=false;
String kilometerShown[14],kilometerStatus="";void*jobs=(void*)1;bool accept=true;unsigned queued=0;Job sent={};
int xQueueSend(void*,const Job*j,unsigned){if(!accept)return 0;sent=*j;++queued;return 1;}
struct Obd{unsigned cancelled=0;void cancelDiagnostics(){++cancelled;}void prepareStart(){}void prepareDiagnostics(){}}obd;
UiSession uiSession={};int activePage=13;std::vector<std::string>commands;unsigned bytes=0;
uint16_t themeAccent(){return UI_ACCENT;}
void command(const String&s){commands.push_back(s.s);bytes+=s.length()+3;}
void indicatorText(unsigned x,unsigned y,unsigned w,unsigned h,const String&s,uint16_t c=65535,uint16_t bg=UI_CARD){assert(x+w<=480&&y+h<=320);command("xstr "+String(x)+","+String(y)+","+String(w)+","+String(h)+",0,"+String(c)+","+String(bg)+",1,1,1,\""+s.s.substr(0,38)+"\"");}
void navigate(const String&,int page){activePage=page;kilometerOpen=false;}
#include "../firmware/NextionBluetooth/OdometerUi.h"
'''
a=source.index('      if(e.at!=kilometerRequest||kilometerSimulated)continue;');b=source.index('\n    }else if(e.type==FF_BEGIN',a)
ui+='void consumeKilometers(const Event&e){\n'+source[a:b].replace('continue;','return;')+'\n}\n'
ui+=r'''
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
'''
env=os.environ.copy();env['PATH']=r'C:\msys64\ucrt64\bin;'+env['PATH'];result={}
for name,code in [('km_reader_actual_1_0_20',worker),('km_ui_actual_1_0_20',ui)]:
 p=t/(name+'.cpp');p.write_text(code,encoding='utf-8');run=subprocess.run([r'C:\msys64\ucrt64\bin\g++.exe','-std=c++17','-O2',str(p),'-o',str(p.with_suffix('.exe'))],capture_output=True,text=True,env=env);assert run.returncode==0,run.stderr
 run=subprocess.run([str(p.with_suffix('.exe'))],capture_output=True,text=True,env=env);assert run.returncode==0,run.stdout+run.stderr
 (t/(name+'.log')).write_text(run.stdout,encoding='utf-8');print(run.stdout.splitlines()[-1]);result[name]='PASS'
reader=(fw/'OdometerReader.cpp').read_text(encoding='utf-8');assert 'read("04"' not in reader and 'odometerMm' not in reader and 'sample(' not in reader
(t/'km_dates_1_0_20.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
