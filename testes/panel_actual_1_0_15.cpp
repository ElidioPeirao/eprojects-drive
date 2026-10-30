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
static const char *SHORT_LABELS[SIGNAL_COUNT]={"ROTACAO","VELOCIDADE","TEMP. MOTOR","TEMP. OLEO","TEMP. ADM.","BORBOLETA","CARGA MOTOR","MAP ABSOLUTO","TENSAO ECU","FLUXO MAF","AVANCO IGN.","COMBUSTIVEL","TEMPO MOTOR","PRESS. COMB.","TEMP. EXTERNA","TURBO RELATIVO","PRESS. RAIL","STFT B1","LTFT B1","BORBOLETA B","PEDAL D","PEDAL E","EGR COMAND.","ERRO EGR","PURGA EVAP","CATALIS. B1","CATALIS. B2","CONSUMO HOR.","PRESS. ATM.","DIST. MIL","PRESS. OLEO"};
struct Experience{bool compact=false;unsigned accent=0;}experience;
Experience&currentExperience(){return experience;}uint16_t experienceAccent(unsigned){return UI_ACCENT;}
// Replica apenas a forma da configuracao; os algoritmos renderizados sao extraidos do .ino.
struct Config{bool compact=false;unsigned accent=0;}config;
unsigned selectedList(unsigned*out){unsigned ids[]={0,7,2,1,13,8};for(unsigned i=0;i<amount;++i)out[i]=ids[i];return amount;}
std::vector<std::string> commands;unsigned bytes=0;
uint16_t themeAccent(){return UI_ACCENT;}
void command(const String&s){commands.push_back(s.s);bytes+=s.length()+3;}
void picture(unsigned x,unsigned y,unsigned id){assert(id<UI_RESOURCE_COUNT);assert(x+ASSET_SIZE[id][0]<=480&&y+ASSET_SIZE[id][1]<=320);command(String("pic ")+String(x)+","+String(y)+","+String(id));}
void text(const char*n,const String&s,unsigned){command(String(n)+".txt=\""+s+"\"");}
void indicatorText(unsigned,unsigned,unsigned,unsigned,const String&,uint16_t=65535,uint16_t=UI_CARD){}
void clearCaches(){navDrawn=false;panelRepairAt=0;for(auto&v:cardValues)v="\x01";for(auto&v:cardLabels)v="\x01";for(auto&v:cardUnits)v="\x01";}

void drawDecimal(unsigned x,unsigned y,const DigitSet &g){
 DecimalMark m=decimalMarkGeometry(g.dot,g.h);
 command("fill "+String(x)+","+String(y)+","+String(g.dot)+","+String(g.h)+","+String(UI_CARD));
 command("fill "+String(x+m.x)+","+String(y+m.y)+","+String(m.w)+","+String(m.h)+","+String(themeAccent()));
 command("line "+String(x+m.x+m.w-1)+","+String(y+m.y+m.h-1)+","+String(x+m.tailX)+","+String(y+m.tailY)+","+String(themeAccent()));
 command("line "+String(x+m.x+m.w-2)+","+String(y+m.y+m.h-1)+","+String(x+m.tailX)+","+String(y+m.tailY-1)+","+String(themeAccent()));
}

void drawNumber(unsigned slot,const String &value){
 unsigned layout=activePage-3;
 const UiBox &box=VALUE_BOXES[layout][slot];
 String name="tV"+String(slot);
 auto choose=[&](const String &s,unsigned &width)->const DigitSet*{
  unsigned firstSet=activePage==3?0:activePage==4?1:2;
  for(unsigned gi=firstSet;gi<DIGIT_COUNT;++gi){
   const auto &g=DIGITS[gi];unsigned candidate=0;
   for(unsigned i=0;i<s.length();++i)candidate+=s[i]=='.'?g.dot:g.w;
   if(candidate<=box.w&&g.h<=box.h){width=candidate;return &g;}
  }
  return nullptr;
 };
 unsigned width=0;const DigitSet *chosen=choose(value,width);
 if(!chosen){text(name.c_str(),value,16);command("vis "+name+",1");return;}
 bool previousNumeric=cardValues[slot].startsWith("N:");
 String previous=previousNumeric?cardValues[slot].substring(2):"";
 unsigned oldWidth=0;const DigitSet *oldSet=previousNumeric?choose(previous,oldWidth):nullptr;
 bool sameCells=oldSet&&oldSet->first==chosen->first&&oldWidth==width&&previous.length()==value.length();
 if(sameCells)for(unsigned i=0;i<value.length();++i)if((value[i]=='.')!=(previous[i]=='.'))sameCells=false;
 // Oculta o componente nativo antes do desenho. .txt="" pode repintar seu
 // fundo depois dos sprites, apagando o primeiro digito ou a virgula.
 if(!oldSet)command("vis "+name+",0");
 if(!sameCells)command("fill "+String(box.x)+","+String(box.y)+","+String(box.w)+","+String(box.h)+","+String(UI_CARD));
 unsigned x=box.x+(box.w-width)/2,y=box.y+(box.h-chosen->h)/2;
 for(unsigned i=0;i<value.length();++i){
  char ch=value[i];unsigned glyph=ch=='.'?10:ch=='-'?11:(unsigned)(ch-'0');
  if(glyph>11)continue;
  if(ch=='.')drawDecimal(x,y,*chosen);
  else picture(x,y,chosen->first+glyph); // Todos os digitos, inclusive zeros estaveis.
  x+=ch=='.'?chosen->dot:chosen->w;
 }
}

void renderPanel(){

 unsigned ids[SIGNAL_COUNT];unsigned total=selectedList(ids),pages=(total+5)/6;
 unsigned count=min(6U,total-panelPage*6);
 bool repair=!navDrawn||panelRepairDue(millis(),panelRepairAt);
 if(repair)panelRepairAt=millis();
 // Painel sem barras decorativas: foco no valor, nome e unidade.
 if(!navDrawn){
  // Uma unica fonte visual por regiao: nomes/unidades nativos, valores em sprites.
  // Ocultar todos os componentes vem antes de repintar qualquer cartao.
  for(unsigned slot=0;slot<count;++slot){
   command("vis tLabel"+String(slot)+",0");command("vis tUnit"+String(slot)+",0");command("vis tV"+String(slot)+",0");
  }
  command(String("tsw hPrev,")+(pages>1?"1":"0"));command(String("tsw hNext,")+(pages>1?"1":"0"));
  if(pages>1){command("vis tPager,1");text("tPager",String(panelPage+1)+"/"+String(pages),7);}
  else {command("vis tPager,0");command("fill 190,6,105,28,"+String(UI_BG));}
  navDrawn=true;
 }
 for(unsigned slot=0;slot<count;++slot){
  unsigned index=ids[panelPage*6+slot];const SignalDef &s=SIGNALS[index];
  String label=String(index);
  if(label!=cardLabels[slot]){
   const UiBox &box=LABEL_BOXES[activePage-3][slot];indicatorText(box.x,box.y,box.w,box.h,SHORT_LABELS[index],42260,UI_CARD);cardLabels[slot]=label;
  }
  if(label!=cardUnits[slot]){
   const UiBox &box=UNIT_BOXES[activePage-3][slot];
   indicatorText(box.x,box.y,box.w,box.h,SIGNALS[index].unit,65535,UI_CARD);
   if(!currentExperience().compact&&(index==2||index==3||index==4||index==8)){
    unsigned x=box.x+box.w-15,y=box.y+(box.h-14)/2;
    if(index==8){
     command("draw "+String(x)+","+String(y+3)+","+String(x+11)+","+String(y+11)+","+String(themeAccent()));
     command("fill "+String(x+12)+","+String(y+5)+",2,4,"+String(themeAccent()));
    }else{
     command("draw "+String(x+4)+","+String(y)+","+String(x+8)+","+String(y+9)+","+String(themeAccent()));
     command("cirs "+String(x+6)+","+String(y+10)+",3,"+String(themeAccent()));
    }
   }
   cardUnits[slot]=label;
  }
  String value;bool numeric=false;
  if((pidKnown&(1UL<<index))&&!(pidAvailable&(1UL<<index)))value="SEM PID";
  else if(obdReading&&!(pidKnown&(1UL<<index)))value="SEM INFO";
  else if(readings[index].valid){char buffer[24];signalFormat(index,readings[index].value,buffer,sizeof(buffer));value=buffer;numeric=true;}
  else value="---";
  String key=String(numeric?"N:":"T:")+value;
  if(key!=cardValues[slot]||(numeric&&repair)){
   if(numeric)drawNumber(slot,value);
   else {String name="tV"+String(slot);text(name.c_str(),value,18);command("vis "+name+",1");}
   cardValues[slot]=key;
  }
 }
}


void frame(const char*label,bool reset=false){
 if(reset)clearCaches();commands.clear();bytes=0;renderPanel();assert(bytes<2600);
 std::cout<<"FRAME "<<activePage<<" "<<label<<" "<<reset<<"\n";
 unsigned ids[SIGNAL_COUNT];selectedList(ids);
 for(unsigned i=0;i<amount;++i){char b[24];unsigned id=ids[i];
  if(!(pidAvailable&(1UL<<id)))snprintf(b,sizeof(b),"SEM PID");
  else signalFormat(id,readings[id].value,b,sizeof(b));
  std::cout<<"EXPECT "<<i<<" "<<b<<"\n";
 }
 for(auto&cmd:commands)std::cout<<cmd<<"\n";
}
int main(){
 for(amount=1;amount<=6;++amount){
  activePage=amount+2;experience.compact=false;clockMs=100;
  for(auto&v:readings){v.valid=true;v.value=0;}
  readings[0].value=870;readings[7].value=90;readings[2].value=90;readings[13].value=350;readings[8].value=1420;
  frame("ENTER",true);
  clockMs=200;frame("UNCHANGED");
  clockMs=1100;frame("REPAIR");
  clockMs=1150;readings[0].value=871;readings[7].value=91;frame("CHANGE");
  clockMs=1200;frame("RETURN",true);
  clockMs=1250;pidAvailable&=~(1UL<<7);frame("UNSUPPORTED");
  clockMs=1300;pidAvailable=ALL_SIGNAL_MASK;readings[7].value=90;frame("RESTORED");
  clockMs=1400;experience.compact=true;frame("COMPACT",true);
  int values[]={0,9,90,99,100,870,999,1000,-1,-40};
  for(int v:values){clockMs+=200;readings[0].value=v;readings[7].value=v;readings[2].value=v;frame("VALUES");}
 }
}
