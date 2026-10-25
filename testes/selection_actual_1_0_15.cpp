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
struct Experience{bool compact=false;unsigned accent=0;}experience;
Experience&currentExperience(){return experience;}uint16_t experienceAccent(unsigned){return UI_ACCENT;}
// Replica apenas a forma da configuracao; os algoritmos renderizados sao extraidos do .ino.
struct Config{bool compact=false;unsigned accent=0;}config;
unsigned selectedList(unsigned*out){unsigned ids[]={0,7,2,1,13,8};for(unsigned i=0;i<amount;++i)out[i]=ids[i];return amount;}
std::vector<std::string> commands;unsigned bytes=0;
void command(const String&s){commands.push_back(s.s);bytes+=s.length()+3;}
void picture(unsigned x,unsigned y,unsigned id){assert(id<UI_RESOURCE_COUNT);assert(x+ASSET_SIZE[id][0]<=480&&y+ASSET_SIZE[id][1]<=320);command(String("pic ")+String(x)+","+String(y)+","+String(id));}
void text(const char*n,const String&s,unsigned){command(String(n)+".txt=\""+s+"\"");}
void clearCaches(){navDrawn=false;panelRepairAt=0;for(auto&v:cardValues)v="\x01";for(auto&v:cardLabels)v="\x01";for(auto&v:cardUnits)v="\x01";}


static const unsigned SELECT_ORDER[SIGNAL_COUNT]={0,1,2,3,4,8,6,5,7,15,9,13,16,28,10,11,12,14,17,18,19,20,21,22,23,24,25,26,27,29};
static const char *SHORT_LABELS[SIGNAL_COUNT]={"ROTACAO","VELOCIDADE","TEMP. MOTOR","TEMP. OLEO","TEMP. ADM.","BORBOLETA","CARGA MOTOR","MAP ABSOLUTO","TENSAO ECU","FLUXO MAF","AVANCO IGN.","COMBUSTIVEL","TEMPO MOTOR","PRESS. COMB.","TEMP. EXTERNA","TURBO RELATIVO","PRESS. RAIL","STFT B1","LTFT B1","BORBOLETA B","PEDAL D","PEDAL E","EGR COMAND.","ERRO EGR","PURGA EVAP","CATALIS. B1","CATALIS. B2","CONSUMO HOR.","PRESS. ATM.","DIST. MIL"};

bool session=true;bool dataSession(){return session;}
uint32_t selectedSignals=3;unsigned selectorPage=0;
String optionLabels[8],optionInfo[8];int optionChecks[8]={-1,-1,-1,-1,-1,-1,-1,-1};
bool has(const std::string&s){return std::find(commands.begin(),commands.end(),s)!=commands.end();}

void renderSelection(){
 text("tSelected",String(signalCount(selectedSignals))+" / 12",24);
 text("tSelPage",String(selectorPage+1)+" / "+String((SIGNAL_COUNT+7)/8),8);
 for(unsigned row=0;row<8;++row){
  unsigned order=selectorPage*8+row;unsigned index=order<SIGNAL_COUNT?SELECT_ORDER[order]:SIGNAL_COUNT;
  unsigned state=panelSensorState(index,SIGNAL_COUNT,dataSession(),pidKnown,pidAvailable);
  bool selected=index<SIGNAL_COUNT&&(selectedSignals&(1UL<<index));
  bool enabled=index<SIGNAL_COUNT&&panelSensorCanToggle(state,selected);
  bool dim=state==PANEL_SENSOR_PENDING||state==PANEL_SENSOR_UNSUPPORTED;
  String label=index<SIGNAL_COUNT?String(index)+":"+String(state):"";
  if(label!=optionLabels[row]){
   String name="tOpt"+String(row);
   text(name.c_str(),index<SIGNAL_COUNT?SHORT_LABELS[index]:"",24);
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

int main(){
 unsigned cases=0;
 for(int connected=0;connected<2;++connected)for(int caps=0;caps<3;++caps)for(int chosen=0;chosen<2;++chosen)for(selectorPage=0;selectorPage<4;++selectorPage){
  session=connected;pidKnown=caps==0?0:ALL_SIGNAL_MASK;pidAvailable=caps==2?ALL_SIGNAL_MASK:0;selectedSignals=chosen?ALL_SIGNAL_MASK:0;
  for(auto&v:optionLabels)v="\x01";for(auto&v:optionChecks)v=-1;
  commands.clear();renderSelection();
  for(unsigned row=0;row<8;++row){
   unsigned at=selectorPage*8+row;bool exists=at<SIGNAL_COUNT;
   bool enable=exists&&(chosen||!connected||caps==2);
   assert(has("tsw hOpt"+std::to_string(row)+","+(enable?"1":"0")));
   if(exists&&connected&&caps!=2)assert(has("tOpt"+std::to_string(row)+".pco=25388"));
   ++cases;
  }
 }
 std::cout<<"PASS: renderSelection real, "<<cases<<" linhas com cor e toque corretos.\n";
}
