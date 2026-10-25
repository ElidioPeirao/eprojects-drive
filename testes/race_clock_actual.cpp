#include <string>
#include <vector>
#include <iostream>
#include <cassert>
#include <type_traits>
#include "../firmware/NextionBluetooth/PanelUi.h"
#include "../firmware/NextionBluetooth/DecimalMark.h"
class String{
public: std::string s;
 String(const char*p=""):s(p){} String(const std::string&p):s(p){}
 template<class T,typename std::enable_if<std::is_arithmetic<T>::value,int>::type =0>String(T x):s(std::to_string(x)){}
 unsigned length()const{return s.size();}char operator[](unsigned i)const{return s.at(i);}
 bool operator==(const String&o)const{return s==o.s;}bool operator!=(const String&o)const{return s!=o.s;}
 friend String operator+(const String&a,const String&b){return String(a.s+b.s);}
};
String raceClockShown="";
std::vector<std::string> commands;
void command(const String&s){commands.push_back(s.s);}
void picture(unsigned x,unsigned y,unsigned id){assert(id<UI_RESOURCE_COUNT);assert(x+ASSET_SIZE[id][0]<=480&&y+ASSET_SIZE[id][1]<=320);command(String("pic ")+String(x)+","+String(y)+","+String(id));}
void text(const char*,const String&,unsigned){assert(!"Native clock must stay hidden");}
void drawDecimal(unsigned x,unsigned y,const DigitSet &g){
 DecimalMark m=decimalMarkGeometry(g.dot,g.h);
 command("fill "+String(x)+","+String(y)+","+String(g.dot)+","+String(g.h)+","+String(UI_CARD));
 command("fill "+String(x+m.x)+","+String(y+m.y)+","+String(m.w)+","+String(m.h)+",65535");
 command("line "+String(x+m.x+m.w-1)+","+String(y+m.y+m.h-1)+","+String(x+m.tailX)+","+String(y+m.tailY)+",65535");
 command("line "+String(x+m.x+m.w-2)+","+String(y+m.y+m.h-1)+","+String(x+m.tailX)+","+String(y+m.tailY-1)+",65535");
}
void raceClock(const String &value){
 if(value==raceClockShown)return;
 const UiBox &box=RACE_CLOCK_BOX;
 auto choose=[&](const String &s,unsigned &width)->const DigitSet*{
  for(unsigned i=1;i<DIGIT_COUNT;++i){const auto &g=DIGITS[i];unsigned w=0;
   for(unsigned k=0;k<s.length();++k)w+=s[k]=='.'?g.dot:g.w;
   if(w<=box.w&&g.h<=box.h){width=w;return &g;}
  }return nullptr;
 };
 unsigned width=0,ow=0;bool numeric=value!="---";
 const DigitSet *g=numeric?choose(value,width):nullptr;
 const DigitSet *old=raceClockShown!=""&&raceClockShown!="---"?choose(raceClockShown,ow):nullptr;
 bool same=g&&old&&g->first==old->first&&width==ow&&value.length()==raceClockShown.length();
 if(same)for(unsigned i=0;i<value.length();++i)if((value[i]=='.')!=(raceClockShown[i]=='.'))same=false;
 if(!same){command("fill "+String(box.x)+","+String(box.y)+","+String(box.w)+","+String(box.h)+","+String(UI_CARD));}
 if(g){
  unsigned x=box.x+(box.w-width)/2,y=box.y+(box.h-g->h)/2;
  for(unsigned i=0;i<value.length();++i){
   char c=value[i];unsigned id=c=='.'?10:c=='-'?11:c-'0';
   if(c=='.')drawDecimal(x,y,*g);
   // Repinta tambem o zero e os digitos que nao mudaram; repara um glifo perdido.
   else picture(x,y,g->first+id);
   x+=c=='.'?g->dot:g->w;
  }
  }else{
  // O componente nativo fica oculto para nao apagar os sprites por refresh.
  const auto &blank=DIGITS[1];unsigned x=box.x+(box.w-3*blank.w)/2;
  for(unsigned i=0;i<3;++i)picture(x+i*blank.w,box.y+(box.h-blank.h)/2,blank.first+11);
 }
 raceClockShown=value;
}

int main(){
 const char *values[]={"---","0.00","0.01","0.09","0.10","0.99","1.00","1.01","9.99","10.00","99.99","100.00","120.00","---","0.00","0.01"};
 for(auto v:values){commands.clear();raceClock(v);std::cout<<"FRAME "<<v<<"\n";for(auto &cmd:commands)std::cout<<cmd<<"\n";}
 commands.clear();raceClock("0.01");assert(commands.empty());
}
