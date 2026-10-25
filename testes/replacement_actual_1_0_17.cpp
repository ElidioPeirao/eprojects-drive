#include "../firmware/NextionBluetooth/CardReplacement.h"
#include "../firmware/NextionBluetooth/HmiGesture.h"
#include "../firmware/NextionBluetooth/IndicatorStats.h"
#include <string>
#include <vector>
#include <iostream>
#include <cassert>
#include <type_traits>
#include <algorithm>
#include "../firmware/NextionBluetooth/PanelUi.h"
#include "../firmware/NextionBluetooth/DecimalMark.h"
#include "../firmware/NextionBluetooth/Signals.h"
#include "../firmware/NextionBluetooth/PanelPolicy.h"
using std::min;
class String{
public:std::string s;
 String(const char*p=""):s(p){}String(const std::string&p):s(p){}
 template<class T,typename std::enable_if<std::is_arithmetic<T>::value,int>::type =0>String(T x):s(std::to_string(x)){}
 String&operator+=(const String&o){s+=o.s;return *this;}
 unsigned length()const{return s.size();}char operator[](unsigned i)const{return s.at(i);}
 bool startsWith(const char*p)const{return s.rfind(p,0)==0;}String substring(unsigned i)const{return s.substr(i);}
 const char*c_str()const{return s.c_str();}
 bool operator==(const String&o)const{return s==o.s;}bool operator!=(const String&o)const{return s!=o.s;}
 friend String operator+(const String&a,const String&b){return String(a.s+b.s);}
};
int activePage=3;unsigned panelPage=0,amount=1;bool navDrawn=false,obdReading=true;
uint32_t clockMs=100,panelRepairAt=0,pidKnown=ALL_SIGNAL_MASK,pidAvailable=ALL_SIGNAL_MASK;
uint32_t millis(){return clockMs;}
String cardValues[6],cardLabels[6],cardUnits[6];
struct SensorValue{int32_t value=0;bool valid=true;}readings[SIGNAL_COUNT];
PanelExperience experience;
PanelExperience&currentExperience(){return experience;}
// Replica apenas a forma da configuracao; os algoritmos renderizados sao extraidos do .ino.
struct Config{bool compact=false;unsigned accent=0;}config;
uint32_t selectedSignals=DEFAULT_SIGNAL_MASK;
unsigned selectedList(unsigned*out){return experienceList(&experience,selectedSignals,out);}
std::vector<std::string> commands;unsigned bytes=0;
void command(const String&s){commands.push_back(s.s);bytes+=s.length()+3;}
void picture(unsigned x,unsigned y,unsigned id){assert(id<UI_RESOURCE_COUNT);assert(x+ASSET_SIZE[id][0]<=480&&y+ASSET_SIZE[id][1]<=320);command(String("pic ")+String(x)+","+String(y)+","+String(id));}
void text(const char*n,const String&s,unsigned){command(String(n)+".txt=\""+s+"\"");}
void clearCaches(){navDrawn=false;panelRepairAt=0;for(auto&v:cardValues)v="\x01";for(auto&v:cardLabels)v="\x01";for(auto&v:cardUnits)v="\x01";}


static const unsigned SELECT_ORDER[SIGNAL_COUNT]={0,1,2,3,4,8,6,5,7,15,9,13,16,28,10,11,12,14,17,18,19,20,21,22,23,24,25,26,27,29};
static const char *SHORT_LABELS[SIGNAL_COUNT]={"ROTACAO","VELOCIDADE","TEMP. MOTOR","TEMP. OLEO","TEMP. ADM.","BORBOLETA","CARGA MOTOR","MAP ABSOLUTO","TENSAO ECU","FLUXO MAF","AVANCO IGN.","COMBUSTIVEL","TEMPO MOTOR","PRESS. COMB.","TEMP. EXTERNA","TURBO RELATIVO","PRESS. RAIL","STFT B1","LTFT B1","BORBOLETA B","PEDAL D","PEDAL E","EGR COMAND.","ERRO EGR","PURGA EVAP","CATALIS. B1","CATALIS. B2","CONSUMO HOR.","PRESS. ATM.","DIST. MIL"};

bool session=true,indicatorOpen=false,dirty=true,replacementMode=false,replacementHeading=false,replacementAwaitPress=false,profilesDirty=false;
bool panelVisible(){return activePage>=3&&activePage<=8;}bool dataSession(){return session;}
unsigned replacementOld=0,replacementChoice=0,selectorPage=0;uint32_t replacementMask=0,selectionSaveAt=0;
int replacementProfile=-1,activeProfile=0,selectionReturnPage=0;
HmiGesture touchGesture={};ProfileStore profileStore={};
String optionLabels[8],optionInfo[8];int optionChecks[8]={-1,-1,-1,-1,-1,-1,-1,-1};
unsigned persisted=0,experienceSaves=0,returns=0;uint32_t savedMask=0;PanelExperience savedExperience={};
struct ObdMock{uint32_t mask=0;void setSelection(uint32_t m){mask=m;}}obd;
String safeText(const String&v,unsigned n){return v.s.substr(0,n);}
void saveExperience(){savedExperience=experience;++experienceSaves;}
void persistSelection(){savedMask=selectedSignals;selectionSaveAt=0;profilesDirty=false;profilesSeal(&profileStore);++persisted;}
void navigate(const String&,int page){activePage=page;touchGesture={};replacementHeading=false;for(auto&v:optionLabels)v="\x01";for(auto&v:optionChecks)v=-1;if(page!=9)replacementMode=false;}
void showPanel(){++returns;unsigned ids[30],n=selectedList(ids);navigate("",session?2+std::min(6U,n-panelPage*6):0);}
bool has(const std::string&v){return std::find(commands.begin(),commands.end(),v)!=commands.end();}

void indicatorText(unsigned x,unsigned y,unsigned w,unsigned h,const String &value,uint16_t color=65535,uint16_t bg=UI_CARD){
 command("xstr "+String(x)+","+String(y)+","+String(w)+","+String(h)+",0,"+String(color)+","+String(bg)+",1,1,1,\""+safeText(value,38)+"\"");
}

void renderSelection(){
 if(replacementMode){
  text("tSelected",SHORT_LABELS[replacementOld],18);
  if(!replacementHeading){indicatorText(12,43,230,28,"Trocar indicador",65535,UI_BG);replacementHeading=true;}
 }else text("tSelected",String(signalCount(selectedSignals))+" / 12",24);
 text("tSelPage",String(selectorPage+1)+" / "+String((SIGNAL_COUNT+7)/8),8);
 for(unsigned row=0;row<8;++row){
  unsigned order=selectorPage*8+row;unsigned index=order<SIGNAL_COUNT?SELECT_ORDER[order]:SIGNAL_COUNT;
  unsigned state=panelSensorState(index,SIGNAL_COUNT,dataSession(),pidKnown,pidAvailable);
  bool used=index<SIGNAL_COUNT&&(selectedSignals&(1UL<<index));
  bool selected=replacementMode?index==replacementChoice:used;
  bool enabled=index<SIGNAL_COUNT&&(replacementMode?
   cardReplacementAllowed(selectedSignals,replacementOld,index,dataSession(),pidKnown,pidAvailable):panelSensorCanToggle(state,selected));
  bool dim=state==PANEL_SENSOR_PENDING||state==PANEL_SENSOR_UNSUPPORTED||(replacementMode&&used&&index!=replacementOld);
  String label=index<SIGNAL_COUNT?String(index)+":"+String(state)+(replacementMode?":R":""):"";
  if(label!=optionLabels[row]){
   String name="tOpt"+String(row);
   String title=index<SIGNAL_COUNT?SHORT_LABELS[index]:"";
   if(replacementMode&&index<SIGNAL_COUNT){if(index==replacementOld)title+=" ATUAL";else if(used)title+=" EM USO";}
   text(name.c_str(),title,24);
   command(name+".pco="+String(dim?25388:65535));
   optionLabels[row]=label;optionChecks[row]=-1;
  }
  int checked=selected?1:0;
  if(optionChecks[row]!=checked){
   const auto &box=CHECK_BOXES[row];
   if(dim){
    command("fill "+String(box.x)+","+String(box.y)+","+String(box.w)+","+String(box.h)+","+String(UI_CARD));
    command("draw "+String(box.x+2)+","+String(box.y+2)+","+String(box.x+box.w-3)+","+String(box.y+box.h-3)+",25388");
    if(checked){
     command("line "+String(box.x+6)+","+String(box.y+box.h/2)+","+String(box.x+box.w/2)+","+String(box.y+box.h-7)+",25388");
     command("line "+String(box.x+box.w/2)+","+String(box.y+box.h-7)+","+String(box.x+box.w-6)+","+String(box.y+6)+",25388");
    }
   }else picture(box.x,box.y,checked?CHECK_ON:CHECK_OFF);
   optionChecks[row]=checked;
  }
  // Pode retirar um item antigo do perfil, mas nao adicionar sensor sem suporte.
  command("tsw hOpt"+String(row)+","+(enabled?"1":"0"));
 }

}

void openReplacement(int x,int y){
 if(!panelVisible()||indicatorOpen||replacementMode||!dataSession())return;
 int slot=indicatorCardAt(activePage,x,y);if(slot<0)return;
 unsigned ids[SIGNAL_COUNT],n=selectedList(ids),at=panelPage*6+(unsigned)slot;
 if(at>=n)return;
 replacementOld=replacementChoice=ids[at];replacementMask=selectedSignals;replacementProfile=activeProfile;
 if(selectionSaveAt)persistSelection();
 replacementMode=true;replacementAwaitPress=true;selectionReturnPage=activePage;selectorPage=0;
 for(unsigned i=0;i<SIGNAL_COUNT;++i)if(SELECT_ORDER[i]==replacementOld){selectorPage=i/8;break;}
 navigate("sensores",9);
}

void applyReplacement(){
  if(!dataSession()||selectedSignals!=replacementMask||activeProfile!=replacementProfile){replacementMode=false;showPanel();return;}
  if(replacementChoice==replacementOld){replacementMode=false;showPanel();return;}
  uint32_t next=selectedSignals;
  if(!cardReplace(&currentExperience(),&next,replacementOld,replacementChoice,dataSession(),pidKnown,pidAvailable)){
   text("tSelected","Sem suporte",18);return;
  }
  selectedSignals=next;if(profileSetSignals(&profileStore,activeProfile,next))profilesDirty=true;
  obd.setSelection(next);saveExperience();selectionSaveAt=millis()+1000;persistSelection();
  replacementMode=false;showPanel();return;
}


void setup(unsigned n=12){
 experienceDefaults(&experience);profilesInit(&profileStore);selectedSignals=(1UL<<n)-1;assert(profileSave(&profileStore,0,"DIARIO",selectedSignals));
 activeProfile=0;session=true;indicatorOpen=false;replacementMode=false;panelPage=n>6?1:0;activePage=2+std::min(6U,n-panelPage*6);selectionSaveAt=0;persisted=experienceSaves=returns=0;pidKnown=pidAvailable=ALL_SIGNAL_MASK;
}
int main(){
 unsigned checked=0;
 for(unsigned connected=0;connected<2;++connected)for(unsigned mode=0;mode<2;++mode)for(unsigned caps=0;caps<3;++caps)for(selectorPage=0;selectorPage<4;++selectorPage){
  setup();session=connected;replacementMode=mode;replacementOld=6;replacementChoice=15;activePage=9;
  pidKnown=caps?ALL_SIGNAL_MASK:0;pidAvailable=caps==2?ALL_SIGNAL_MASK:0;
  for(auto&v:optionLabels)v="\x01";for(auto&v:optionChecks)v=-1;replacementHeading=false;commands.clear();bytes=0;renderSelection();assert(bytes<2600);
  for(unsigned row=0;row<8;++row){
   unsigned at=selectorPage*8+row,id=at<SIGNAL_COUNT?SELECT_ORDER[at]:SIGNAL_COUNT;
   bool used=id<SIGNAL_COUNT&&(selectedSignals&(1UL<<id));
   bool enabled=id<SIGNAL_COUNT&&(mode?(connected&&(id==6||(!used&&caps==2))):(!connected||used||caps==2));
   assert(has("tsw hOpt"+std::to_string(row)+","+(enabled?"1":"0")));
   if(id<SIGNAL_COUNT&&((connected&&caps!=2)||(mode&&used&&id!=6)))assert(has("tOpt"+std::to_string(row)+".pco=25388"));
   ++checked;
  }
 }
 setup();unsigned oldMask=selectedSignals;openReplacement(40,110);assert(replacementMode&&replacementOld==6&&activePage==9&&replacementAwaitPress&&replacementChoice==6);
 replacementChoice=15;assert(selectedSignals==oldMask&&profileStore.slots[0].mask==oldMask&&!persisted&&!experienceSaves);
 replacementAwaitPress=false;applyReplacement();assert(!replacementMode&&activePage==8&&panelPage==1&&persisted==1&&experienceSaves==1);
 assert(savedMask==((oldMask&~(1UL<<6))|(1UL<<15))&&obd.mask==savedMask&&profileStore.slots[0].mask==savedMask&&profilesValid(&profileStore));
 unsigned ids[30];assert(selectedList(ids)==12&&ids[6]==15&&ids[5]==5&&ids[7]==7);assert(savedExperience.order[6]==15);
 setup();oldMask=selectedSignals;openReplacement(40,110);replacementChoice=15;showPanel();assert(selectedSignals==oldMask&&!persisted&&!experienceSaves);
 setup();openReplacement(40,110);replacementChoice=15;pidAvailable&=~(1UL<<15);applyReplacement();assert(replacementMode&&!persisted&&selectedSignals==replacementMask);
 setup();openReplacement(40,110);replacementChoice=15;activeProfile=-1;applyReplacement();assert(!replacementMode&&!persisted);
 setup();openReplacement(40,110);replacementChoice=15;session=false;applyReplacement();assert(!replacementMode&&activePage==0&&!persisted);
 setup(1);openReplacement(30,100);assert(replacementOld==0);applyReplacement();assert(!persisted&&!experienceSaves&&selectedSignals==1&&activePage==3);
 std::cout<<"PASS: "<<checked<<" linhas reais do seletor; aplicar/cancelar, perfil, ordem, pagina 2 e suporte revalidado.\n";
}
