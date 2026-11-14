#include <string>
#include <vector>
#include <map>
#include <array>
#include <algorithm>
#include <cassert>
#include <cstdio>
#include "../firmware/NextionBluetooth/PanelUi.h"
#include "../firmware/NextionBluetooth/Signals.h"
#include "../firmware/NextionBluetooth/PanelPolicy.h"
using std::min;
struct String:std::string{using std::string::string;String(const std::string&s):std::string(s){}String(unsigned n):std::string(std::to_string(n)){}bool startsWith(const char*s)const{return rfind(s,0)==0;}String substring(size_t at)const{return substr(at);}};
struct Reading{bool valid=true;int32_t value=90;}readings[SIGNAL_COUNT];
struct Experience{bool compact=false;}experience;Experience&currentExperience(){return experience;}unsigned themeAccent(){return 64448;}
int activePage=8;unsigned panelPage=0;uint32_t now=1000,panelRepairAt=0,pidKnown=0,pidAvailable=0;bool navDrawn=false,obdReading=false,staged=true,spritesStarted=false;
String cardValues[6],cardLabels[6],cardUnits[6],recordingHeader;
std::vector<unsigned>selection;unsigned selectedList(unsigned*out){std::copy(selection.begin(),selection.end(),out);return selection.size();}uint32_t millis(){return now;}
struct Native{String text;bool visible=true;};std::map<std::string,Native>native;
std::array<bool,6>rawValues{},rawLabels{};std::array<std::string,6>glyphs{};
void nativePaint(){if(staged)assert(!spritesStarted);rawValues.fill(false);rawLabels.fill(false);}
void command(const String&s){
 auto at=s.find(".txt=\"");if(at!=std::string::npos){nativePaint();native[s.substr(0,at)].text=s.substr(at+6,s.size()-at-7);return;}
 if(s.rfind("vis ",0)==0){nativePaint();auto comma=s.find(',');native[s.substr(4,comma-4)].visible=s.substr(comma+1)=="1";return;}
 if(s.find('.')!=std::string::npos&&s.find('=')!=std::string::npos)nativePaint();
}
void text(const char*name,const String&value,size_t=54){command(String(name)+".txt=\""+value+"\"");}
int slotAt(unsigned x,unsigned y){for(unsigned i=0;i<6;i++){auto b=VALUE_BOXES[activePage-3][i];if(b.w&&x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h)return i;}return -1;}
void picture(unsigned x,unsigned y,unsigned id){spritesStarted=true;int i=slotAt(x,y);assert(i>=0);rawValues[i]=true;for(const auto&g:DIGITS)if(id>=g.first&&id<g.first+12){unsigned ch=id-g.first;glyphs[i]+=ch<10?char('0'+ch):'-';return;}assert(false);}
void drawDecimal(unsigned x,unsigned y,const DigitSet&){spritesStarted=true;int i=slotAt(x,y);assert(i>=0);rawValues[i]=true;glyphs[i]+='.';}
void indicatorText(unsigned x,unsigned y,unsigned,unsigned,const String&,uint16_t,uint16_t){for(unsigned i=0;i<6;i++){auto b=LABEL_BOXES[activePage-3][i];if(b.x==x&&b.y==y)rawLabels[i]=true;}}
static const char *SHORT_LABELS[SIGNAL_COUNT]={"ROTACAO","VELOCIDADE","TEMP. MOTOR","TEMP. OLEO","TEMP. ADM.","BORBOLETA","CARGA MOTOR","MAP ABSOLUTO","TENSAO ECU","FLUXO MAF","AVANCO IGN.","COMBUSTIVEL","TEMPO MOTOR","PRESS. COMB.","TEMP. EXTERNA","TURBO RELATIVO","PRESS. RAIL","STFT B1","LTFT B1","BORBOLETA B","PEDAL D","PEDAL E","EGR COMAND.","ERRO EGR","PURGA EVAP","CATALIS. B1","CATALIS. B2","CONSUMO HOR.","PRESS. ATM.","DIST. MIL","PRESS. OLEO"};
const DigitSet*panelNumberGlyphs(unsigned slot,const String&s,unsigned&width){
 const UiBox&box=VALUE_BOXES[activePage-3][slot];unsigned firstSet=activePage==3?0:activePage==4?1:2;
 for(unsigned gi=firstSet;gi<DIGIT_COUNT;++gi){const auto&g=DIGITS[gi];unsigned candidate=0;
  for(unsigned i=0;i<s.length();++i)candidate+=s[i]=='.'?g.dot:g.w;
  if(candidate<=box.w&&g.h<=box.h){width=candidate;return &g;}
 }return nullptr;
}
void drawNumber(unsigned slot,const String &value){
 const UiBox &box=VALUE_BOXES[activePage-3][slot];String name="tV"+String(slot);
 auto choose=[&](const String&s,unsigned&width){return panelNumberGlyphs(slot,s,width);};
 unsigned width=0;const DigitSet *chosen=choose(value,width);
 if(!chosen){text(name.c_str(),value,16);command("vis "+name+",1");return;}
 bool previousNumeric=cardValues[slot].startsWith("N:");
 String previous=previousNumeric?cardValues[slot].substring(2):"";
 unsigned oldWidth=0;const DigitSet *oldSet=previousNumeric?choose(previous,oldWidth):nullptr;
 bool sameCells=oldSet&&oldSet->first==chosen->first&&oldWidth==width&&previous.length()==value.length();
 if(sameCells)for(unsigned i=0;i<value.length();++i)if((value[i]=='.')!=(previous[i]=='.'))sameCells=false;
 // Oculta o componente nativo antes do desenho. .txt="" pode repintar seu
 // fundo depois dos sprites, apagando o primeiro digito ou a virgula.
 // Visibility is staged for all cards by renderPanel before any sprite.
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
 if(!total||panelPage*6>=total)return;
 unsigned count=min(6U,total-panelPage*6);
 bool repair=!navDrawn||panelRepairDue(millis(),panelRepairAt),nativeChanged=false;
 if(repair)panelRepairAt=millis();
 if(!navDrawn){
  // Persistent native captions survive component refreshes; bitmap values follow later.
  // Basic Nextion geometry is fixed. Disable original header hotspots and
  // paint/route the compact pager together with REC in recordingRenderHeader.
  command("tsw hPrev,0");command("tsw hNext,0");command("vis tPager,0");
  navDrawn=true;nativeChanged=true;
 }
 String values[6],keys[6];bool numeric[6]={};
 // Complete all native property/visibility operations before painting any digits.
 for(unsigned slot=0;slot<count;++slot){
  unsigned index=ids[panelPage*6+slot];String label=String(index),n=String(slot);
  if(label!=cardLabels[slot]||repair){
   String name="tLabel"+n;text(name.c_str(),SHORT_LABELS[index],38);
   command(name+".pco=42260");command("vis "+name+",1");cardLabels[slot]=label;nativeChanged=true;
  }
  if(label!=cardUnits[slot]||repair){
   String name="tUnit"+n;text(name.c_str(),SIGNALS[index].unit,24);
   command(name+".pco=65535");command("vis "+name+",1");cardUnits[slot]=label;nativeChanged=true;
  }
  if((pidKnown&(1UL<<index))&&!(pidAvailable&(1UL<<index)))values[slot]="SEM PID";
  else if(obdReading&&!(pidKnown&(1UL<<index)))values[slot]="SEM INFO";
  else if(readings[index].valid){char buffer[24];signalFormat(index,readings[index].value,buffer,sizeof(buffer));values[slot]=buffer;unsigned width=0;numeric[slot]=panelNumberGlyphs(slot,values[slot],width)!=nullptr;}
  else values[slot]="---";
  keys[slot]=String(numeric[slot]?"N:":"T:")+values[slot];
  String name="tV"+n;
  if(numeric[slot]){if(!cardValues[slot].startsWith("N:")){command("vis "+name+",0");nativeChanged=true;}}
  else if(keys[slot]!=cardValues[slot]||repair){text(name.c_str(),values[slot],18);command("vis "+name+",1");nativeChanged=true;}
 }
 for(unsigned slot=0;slot<count;++slot){
  if(numeric[slot]&&(keys[slot]!=cardValues[slot]||repair||nativeChanged))drawNumber(slot,values[slot]);
  cardValues[slot]=keys[slot];
 }
 if(nativeChanged||repair){
  for(unsigned slot=0;slot<count;++slot){unsigned index=ids[panelPage*6+slot];
   if(!currentExperience().compact&&(index==2||index==3||index==4||index==8)){
    const UiBox&box=UNIT_BOXES[activePage-3][slot];unsigned x=box.x+box.w-15,y=box.y+(box.h-14)/2;
    if(index==8){command("draw "+String(x)+","+String(y+3)+","+String(x+11)+","+String(y+11)+","+String(themeAccent()));command("fill "+String(x+12)+","+String(y+5)+",2,4,"+String(themeAccent()));}
    else{command("draw "+String(x+4)+","+String(y)+","+String(x+8)+","+String(y+9)+","+String(themeAccent()));command("cirs "+String(x+6)+","+String(y+10)+",3,"+String(themeAccent()));}
   }
  }
  recordingHeader="";
 }
}


void oldDrawNumber(unsigned slot,const String &value){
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

void oldRenderPanel(){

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
   if(numeric)oldDrawNumber(slot,value);
   else {String name="tV"+String(slot);text(name.c_str(),value,18);command("vis "+name+",1");}
   cardValues[slot]=key;
  }
 }
}


void reset(unsigned count,unsigned offset=0){selection.clear();for(unsigned i=0;i<count;i++)selection.push_back((offset+i)%SIGNAL_COUNT);activePage=count+2;panelPage=0;now=1000;panelRepairAt=0;navDrawn=false;native.clear();rawValues.fill(false);rawLabels.fill(false);for(auto&x:glyphs)x.clear();for(unsigned i=0;i<6;i++)cardValues[i]=cardLabels[i]=cardUnits[i]="\1";for(auto&v:readings){v.valid=true;v.value=90;}pidKnown=pidAvailable=0;obdReading=false;spritesStarted=false;}
void beginFrame(){spritesStarted=false;for(auto&v:glyphs)v.clear();}
void check(unsigned count){for(unsigned i=0;i<count;i++){auto n=std::to_string(i);assert(native["tLabel"+n].visible&&native["tLabel"+n].text==SHORT_LABELS[selection[i]]);assert(native["tUnit"+n].visible&&native["tUnit"+n].text==SIGNALS[selection[i]].unit);if(cardValues[i].startsWith("N:"))assert(rawValues[i]);}}
int main(){
 staged=false;reset(6);oldRenderPanel();for(bool visible:rawLabels)assert(!visible); // conservative underlay repaint reproduces lost transient labels
 staged=true;unsigned scenarios=0;for(unsigned count=1;count<=6;count++)for(unsigned offset=0;offset<SIGNAL_COUNT;offset++){
  reset(count,offset);renderPanel();check(count);beginFrame();now+=120;renderPanel();check(count);
  beginFrame();readings[selection[0]].valid=false;renderPanel();check(count);assert(native["tV0"].text=="---"&&native["tV0"].visible);
  beginFrame();readings[selection[0]].valid=true;renderPanel();check(count);assert(!native["tV0"].visible);
  native["tLabel0"].text="";native["tUnit0"].visible=false;beginFrame();now+=1100;renderPanel();check(count);++scenarios;
 }
 reset(6,7);renderPanel();assert(glyphs[0]=="0.90"); // exact production formatting and sprite zero/decimal
 beginFrame();pidKnown=1u<<7;pidAvailable=0;renderPanel();check(6);assert(native["tV0"].text=="SEM PID");
 reset(6);for(unsigned i=6;i<13;i++)selection.push_back(i);renderPanel();check(6);assert(!native["tPager"].visible);
 assert(PANEL_PREV_BOX.x>=185&&PANEL_PREV_BOX.x+PANEL_PREV_BOX.w<=PANEL_PAGER_BOX.x&&PANEL_PAGER_BOX.x+PANEL_PAGER_BOX.w<=PANEL_NEXT_BOX.x&&PANEL_NEXT_BOX.x+PANEL_NEXT_BOX.w<=PANEL_REC_BOX.x&&PANEL_PAGER_BOX.x+PANEL_PAGER_BOX.w<=PANEL_REC_BOX.x&&PANEL_REC_BOX.x+PANEL_REC_BOX.w<=299);
 printf("Actual card renderer: %u layout/signal combinations, 1-6 cards, status->numeric transitions, stable values, periodic native caption repair, zero/decimal, pagination, all native updates before sprites; prior raw-label design loses text in conservative underlay model. REC/pager do not overlap.\n",scenarios);
}
