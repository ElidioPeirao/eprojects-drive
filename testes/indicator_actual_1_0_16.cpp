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
unsigned selectedList(unsigned*out){unsigned ids[]={0,7,2,1,13,8,15,16,3,4,9,28};for(unsigned i=0;i<amount;++i)out[i]=ids[i];return amount;}
std::vector<std::string> commands;unsigned bytes=0;
void command(const String&s){commands.push_back(s.s);bytes+=s.length()+3;}
void picture(unsigned x,unsigned y,unsigned id){assert(id<UI_RESOURCE_COUNT);assert(x+ASSET_SIZE[id][0]<=480&&y+ASSET_SIZE[id][1]<=320);command(String("pic ")+String(x)+","+String(y)+","+String(id));}
void text(const char*n,const String&s,unsigned){command(String(n)+".txt=\""+s+"\"");}
void clearCaches(){navDrawn=false;panelRepairAt=0;for(auto&v:cardValues)v="\x01";for(auto&v:cardLabels)v="\x01";for(auto&v:cardUnits)v="\x01";}


#include "../firmware/NextionBluetooth/IndicatorStats.h"
IndicatorStats realIndicators[SIGNAL_COUNT]={},demoIndicators[SIGNAL_COUNT]={};
bool demoActive=false,indicatorOpen=true,indicatorDrawn=false,dirty=true;
unsigned indicatorId=0;
uint32_t indicatorDrawAt=0,indicatorRepairAt=0,indicatorResetUntil=0;
String indicatorShown[4],indicatorResetShown;
IndicatorStats*activeIndicators(){return demoActive?demoIndicators:realIndicators;}
bool panelVisible(){return activePage>=3&&activePage<=8;}
bool dataSession(){return true;}
String safeText(const String&v,unsigned n){return v.s.substr(0,n);}
unsigned returns=0;
void showPanel(){indicatorOpen=false;indicatorDrawn=false;++returns;}

void drawDecimal(unsigned x,unsigned y,const DigitSet &g){
 DecimalMark m=decimalMarkGeometry(g.dot,g.h);
 command("fill "+String(x)+","+String(y)+","+String(g.dot)+","+String(g.h)+","+String(UI_CARD));
 command("fill "+String(x+m.x)+","+String(y+m.y)+","+String(m.w)+","+String(m.h)+",65535");
 command("line "+String(x+m.x+m.w-1)+","+String(y+m.y+m.h-1)+","+String(x+m.tailX)+","+String(y+m.tailY)+",65535");
 command("line "+String(x+m.x+m.w-2)+","+String(y+m.y+m.h-1)+","+String(x+m.tailX)+","+String(y+m.tailY-1)+",65535");
}

void indicatorText(unsigned x,unsigned y,unsigned w,unsigned h,const String &value,uint16_t color=65535,uint16_t bg=UI_CARD){
 command("xstr "+String(x)+","+String(y)+","+String(w)+","+String(h)+",0,"+String(color)+","+String(bg)+",1,1,1,\""+safeText(value,38)+"\"");
}

void indicatorNumber(const UiBox &box,const String &value){
 command("fill "+String(box.x)+","+String(box.y)+","+String(box.w)+","+String(box.h)+","+String(UI_CARD));
 unsigned width=0;const DigitSet *g=nullptr;
 for(unsigned i=6;i<DIGIT_COUNT;++i){const auto &candidate=DIGITS[i];unsigned w=0;
  for(unsigned k=0;k<value.length();++k)w+=value[k]=='.'?candidate.dot:candidate.w;
  if(w<=box.w&&candidate.h<=box.h){g=&candidate;width=w;break;}
 }
 if(!g){indicatorText(box.x,box.y,box.w,box.h,value);return;}
 unsigned x=box.x+(box.w-width)/2,y=box.y+(box.h-g->h)/2;
 for(unsigned k=0;k<value.length();++k){char c=value[k];unsigned glyph=c=='.'?10:c=='-'?11:c-'0';
  if(glyph>11)continue;
  if(c=='.')drawDecimal(x,y,*g);else picture(x,y,g->first+glyph);
  x+=c=='.'?g->dot:g->w;
 }
}

void renderIndicator(){
 if(!indicatorOpen||!panelVisible()||indicatorId>=SIGNAL_COUNT)return;
 const unsigned x[4]={20,246,20,246},y[4]={82,82,154,154};
 static const char *labels[]={"ATUAL","MAXIMO","MINIMO","MEDIA"};
 const auto &def=SIGNALS[indicatorId];const auto &stats=activeIndicators()[indicatorId];
 if(!indicatorDrawn){
  unsigned count=activePage-2;
  for(unsigned i=0;i<count;++i){command("vis tV"+String(i)+",0");command("vis tLabel"+String(i)+",0");command("vis tUnit"+String(i)+",0");}
  command("fill 12,44,456,226,"+String(UI_BG));command("draw 12,44,467,269,"+String(UI_ACCENT));
  indicatorText(22,49,390,25,def.label,UI_ACCENT,UI_BG);indicatorText(432,49,28,25,"X",65535,UI_BG);
  command("line 20,77,459,77,"+String(UI_LINE));
  for(unsigned i=0;i<4;++i){
   command("fill "+String(x[i])+","+String(y[i])+",214,68,"+String(UI_CARD));
   command("draw "+String(x[i])+","+String(y[i])+","+String(x[i]+213)+","+String(y[i]+67)+","+String(UI_LINE));
   indicatorText(x[i]+5,y[i]+2,204,18,String(labels[i])+" / "+def.unit,i?38066:65535);
   indicatorShown[i]="\x01";
  }
  command("draw 20,235,137,264,"+String(UI_LINE));indicatorText(22,239,114,22,"Voltar");
  indicatorText(146,239,188,22,demoActive?"MODO TESTE":"Sessao atual",demoActive?UI_ACCENT:38066,UI_BG);
  indicatorResetShown="";indicatorDrawn=true;
 }
 String values[4];char buffer[32];
 bool available=!(pidKnown&(1UL<<indicatorId))||!!(pidAvailable&(1UL<<indicatorId));
 if(available&&readings[indicatorId].valid){signalFormat(indicatorId,readings[indicatorId].value,buffer,sizeof(buffer));values[0]=buffer;}else values[0]="---";
 if(stats.count){signalFormat(indicatorId,stats.high,buffer,sizeof(buffer));values[1]=buffer;signalFormat(indicatorId,stats.low,buffer,sizeof(buffer));values[2]=buffer;}
 else values[1]=values[2]="---";
 indicatorMean(&stats,def.decimals,buffer,sizeof(buffer));values[3]=buffer;
 bool repair=millis()-indicatorRepairAt>=1000;
 if(repair)indicatorRepairAt=millis();
 for(unsigned i=0;i<4;++i)if(values[i]!=indicatorShown[i]||repair){
  UiBox box={(uint16_t)(x[i]+7),(uint16_t)(y[i]+23),200,42};indicatorNumber(box,values[i]);indicatorShown[i]=values[i];
 }
 String reset=indicatorResetUntil?"Confirmar":"Zerar";
 if(reset!=indicatorResetShown){command("fill 342,235,118,30,"+String(UI_ACCENT));indicatorText(344,239,114,22,reset,UI_BG,UI_ACCENT);indicatorResetShown=reset;}
 indicatorDrawAt=millis();
}

void indicatorTap(int x,int y){
 if(!panelVisible()||!dataSession())return;
 if(indicatorOpen){
  unsigned action=indicatorPopupAt(x,y);
  if(action==INDICATOR_CLOSE){showPanel();return;}
  if(action==INDICATOR_RESET){
   uint32_t now=millis();
   if(indicatorResetUntil&&static_cast<int32_t>(now-indicatorResetUntil)<0){indicatorClear(&activeIndicators()[indicatorId]);indicatorResetUntil=0;for(auto &v:indicatorShown)v="\x01";}
   else indicatorResetUntil=now+4000;
   dirty=true;
  }
  return;
 }
 int slot=indicatorCardAt(activePage,x,y);if(slot<0)return;
 unsigned ids[SIGNAL_COUNT],total=selectedList(ids),at=panelPage*6+(unsigned)slot;
 if(at>=total)return;
 indicatorId=ids[at];indicatorOpen=true;indicatorDrawn=false;indicatorResetUntil=0;dirty=true;
}


void emit(const char*label,bool reset=false){
 commands.clear();bytes=0;renderIndicator();assert(bytes<2600);
 std::cout<<"FRAME "<<indicatorId<<" "<<label<<" "<<reset<<"\n";
 const auto&def=SIGNALS[indicatorId];const auto&v=activeIndicators()[indicatorId];
 char text[32];signalFormat(indicatorId,readings[indicatorId].value,text,sizeof(text));std::cout<<"EXPECT 0 "<<text<<"\n";
 if(v.count){signalFormat(indicatorId,v.high,text,sizeof(text));std::cout<<"EXPECT 1 "<<text<<"\n";signalFormat(indicatorId,v.low,text,sizeof(text));std::cout<<"EXPECT 2 "<<text<<"\n";}
 else std::cout<<"EXPECT 1 ---\nEXPECT 2 ---\n";
 indicatorMean(&v,def.decimals,text,sizeof(text));std::cout<<"EXPECT 3 "<<text<<"\n";
 for(auto&c:commands)std::cout<<c<<"\n";
}
int main(){
 int32_t base[]={870,0,90,95,38,150,450,90,1420,1200,75,650,300,350,22,-70,10000,10,-20,400,500,700,50,-50,200,6000,6500,100,101,10,350};
 activePage=8;amount=6;
 for(unsigned id=0;id<SIGNAL_COUNT;++id){
  indicatorId=id;indicatorOpen=true;indicatorDrawn=false;indicatorResetUntil=0;indicatorRepairAt=0;
  indicatorSample(&realIndicators[id],base[id],1);indicatorSample(&realIndicators[id],base[id]+1,1);indicatorSample(&realIndicators[id],base[id]+10,1);indicatorSample(&realIndicators[id],999999,0);
  readings[id].value=base[id]+10;
  clockMs+=1500;emit("OPEN",true);
  for(unsigned k=0;k<4;++k){clockMs+=300;emit(k==3?"REPAIR":"UNCHANGED");}
 }
 indicatorId=7;indicatorDrawn=false;clockMs+=1500;emit("OPEN",true);
 IndicatorStats rpm=realIndicators[0];
 indicatorTap(400,250);assert(indicatorResetUntil&&realIndicators[7].count==3);emit("CONFIRM");
 clockMs+=100;indicatorTap(400,250);assert(!indicatorResetUntil&&!realIndicators[7].count);emit("RESET");
 assert(realIndicators[0].sum==rpm.sum&&realIndicators[0].count==rpm.count);
 indicatorSample(&realIndicators[7],90,1);readings[7].value=90;clockMs+=100;emit("NEW_SAMPLE");
 clockMs+=100;indicatorTap(400,250);assert(indicatorResetUntil);clockMs+=4001;
 // Loop real expira a confirmacao; um toque apos a janela apenas arma novamente.
 indicatorTap(400,250);assert(realIndicators[7].count==1);
 indicatorTap(80,250);assert(!indicatorOpen&&returns==1&&obdReading);
 // Segunda pagina: o mesmo slot deve consultar o indice do perfil, nao slot 0..5.
 amount=12;panelPage=1;indicatorTap(280,120);assert(indicatorOpen&&indicatorId==16);
 indicatorTap(80,250);assert(panelPage==1&&returns==2);
 indicatorTap(160,120);assert(!indicatorOpen); // espaco entre os cartoes
 // Demo mantem banco separado, inclusive ao limpar pelo botao real do popup.
 demoActive=true;indicatorId=7;indicatorOpen=true;indicatorDrawn=false;indicatorResetUntil=0;
 indicatorSample(&demoIndicators[7],250,1);readings[7].value=250;clockMs+=1000;emit("DEMO",true);
 indicatorTap(400,250);clockMs+=100;indicatorTap(400,250);assert(!demoIndicators[7].count&&realIndicators[7].count==1);
 assert(obdReading);
}
