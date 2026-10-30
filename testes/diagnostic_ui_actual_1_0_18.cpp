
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
void indicatorText(unsigned x,unsigned y,unsigned w,unsigned h,const String &value,uint16_t color=65535,uint16_t bg=UI_CARD){
 command("xstr "+String(x)+","+String(y)+","+String(w)+","+String(h)+",0,"+String(color)+","+String(bg)+",1,1,1,\""+safeText(value,38)+"\"");
}
void dtcText(const char *name,const String &value,unsigned slot,uint16_t color=65535){
 String key=value+":"+String(color);if(slot>=24||dtcShown[slot]==key)return;
 text(name,value,slot>=9?41:54);command(String(name)+".pco="+String(color));dtcShown[slot]=key;
}
void renderDtcDesign(){
 if(activePage==14){
  const auto &g=dtcGroups[dtcTab];if(dtcSelected>=g.count)return;
  const auto &e=g.entries[dtcSelected];char code[6];dtcFormat(e.value,code);
  dtcText("tCode",code,0);String description=dtcDescription(e.value);
  int cut=description.length()>51?description.lastIndexOf(' ',51):description.length();if(cut<1)cut=51;
  dtcText("tDesc1",description.substring(0,cut),1);
  dtcText("tDesc2",description.length()>(unsigned)cut?description.substring(cut+1):"",2);
  dtcText("tOrigin",String("ECU ")+e.ecu+" / consulte a montadora",3);
  if(dtcShown[4]=="\x01"){indicatorText(12,235,456,33,"Freeze Frame / dados da falha",UI_BG,themeAccent());dtcShown[4]="drawn";}return;
 }
 const auto &g=dtcGroups[dtcTab];unsigned pages=max(1U,(g.count+2)/3);if(dtcPage>=pages)dtcPage=pages-1;
 dtcText("tStatus",dtcBusy?dtcStatus:dtcStatus.length()?dtcStatus:dtcStateLabel(g.state),0,38066);
 dtcText("tMil",dtcMilKnown?(dtcMilOn?"Luz de injecao: ligada":"Luz de injecao: apagada"):"Luz de injecao: ---",1,dtcMilKnown?(dtcMilOn?64512:2016):38066);
 dtcText("tPager",String(dtcPage+1)+"/"+String(pages),2,38066);
 dtcText("tRun",dtcBusy?"Cancelar":"Ler falhas",3,UI_BG);
 if(dtcShown[4]=="\x01"){
  command("fill 12,45,190,29,"+String(UI_BG));indicatorText(12,45,88,29,"Apagar",UI_BG,themeAccent());indicatorText(110,45,92,29,"KM",UI_BG,themeAccent());dtcShown[4]="drawn";
 }
 if(dtcTabShown!=(int)dtcTab){
  static const char *tabs[3]={"Confirmados","Pendentes","Permanentes"};
  for(unsigned i=0;i<3;++i){unsigned x=12+i*154;uint16_t fill=i==dtcTab?themeAccent():UI_CARD;
   command("fill "+String(x+1)+",83,146,31,"+String(fill));
   String name="tTab"+String(i);command(name+".bco="+String(fill));command(name+".pco="+String(i==dtcTab?UI_BG:65535));text(name.c_str(),tabs[i],18);
  }dtcTabShown=dtcTab;
 }
 for(unsigned i=0;i<3;++i){unsigned ix=dtcPage*3+i;char code[6]={};bool exists=ix<g.count;if(exists)dtcFormat(g.entries[ix].value,code);
  String name="tCode"+String(i);dtcText(name.c_str(),exists?code:"---",9+i);
  name="tDesc"+String(i);dtcText(name.c_str(),exists?dtcDescription(g.entries[ix].value):(i==0&&g.state==DTC_OK?"Nenhum codigo retornado":""),12+i);
  String enable=exists?"1":"0";if(dtcShown[15+i]!=enable){command("tsw hCode"+String(i)+","+enable);dtcShown[15+i]=enable;}
 }
}
void renderLoading(){
 if(bootReconnect.painted)return;
 command("tsw 255,0");command("vis 255,0");command("fill 0,0,480,320,"+String(UI_BG));
 indicatorText(20,35,440,42,"EPROJECTS DRIVE",themeAccent(),UI_BG);
 indicatorText(20,116,440,36,"Conectando ao seu OBD2...",65535,UI_BG);
 indicatorText(20,161,440,28,"Reconexao automatica",38066,UI_BG);
 command("fill 100,222,280,5,"+String(themeAccent()));bootReconnect.painted=1;
}
void renderDtcModal(){
 if(dtcModalPainted)return;
 command("tsw 255,0");command("vis 255,0");command("fill 0,0,480,320,"+String(UI_BG));
 indicatorText(15,20,450,35,"APAGAR FALHAS",themeAccent(),UI_BG);
 indicatorText(15,67,450,26,"Ignicao ligada / motor desligado",65535,UI_BG);
 indicatorText(15,101,450,24,"Apaga DTCs e dados congelados.",65535,UI_BG);
 indicatorText(15,130,450,24,"Reinicia monitores de emissao.",64512,UI_BG);
 indicatorText(15,158,450,24,"Nao corrige a causa do defeito.",38066,UI_BG);
 indicatorText(15,184,450,24,"Permanentes dependem da propria ECU.",38066,UI_BG);
 indicatorText(20,220,210,44,"Cancelar",65535,UI_CARD);
 indicatorText(250,220,210,44,"Confirmar",UI_BG,themeAccent());dtcModalPainted=true;
}
void diagnosticTap(int x,int y){
 if(activePage!=13||!uiAction(&uiSession,uiSession.token))return;
 if(kilometerOpen){kilometerTap(x,y);return;}
 if(!dtcClearModal&&x>=110&&x<202&&y>=45&&y<74){kilometerOpen=true;startKilometers();dirty=true;return;}
 if(!dtcClearModal){if(!dtcBusy&&x>=12&&x<100&&y>=45&&y<74){dtcClearModal=true;dtcModalPainted=false;dirty=true;}return;}
 if(y<220||y>=264)return;
 if(x>=20&&x<230){navigate("diagnostico",13);return;}
 if(x<250||x>=460||dtcBusy)return;
 if(demoActive){for(unsigned i=0;i<2;++i){dtcGroups[i].count=0;dtcGroups[i].state=DTC_OK;}dtcMilOn=false;dtcMilKnown=true;dtcStatus="SIMULACAO: falhas apagadas apenas no teste.";navigate("diagnostico",13);return;}
 if(!linkUp||busy){dtcStatus="Conecte o OBD2 e aguarde a leitura.";navigate("diagnostico",13);return;}
 autoStartAt=0;obd.prepareStart();obd.prepareDiagnostics();dtcBusy=true;dtcStatus="Verificando condicoes para apagar...";
 enqueue(CLEAR_DTC);navigate("diagnostico",13);
}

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
