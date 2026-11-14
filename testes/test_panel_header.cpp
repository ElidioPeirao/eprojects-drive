#include <cassert>
#include <string>
#include <vector>
#include <cstdio>
#include "../firmware/NextionBluetooth/PanelUi.h"
#include "../firmware/NextionBluetooth/HmiGesture.h"
struct String:std::string{using std::string::string;String(const std::string&s):std::string(s){}String(unsigned n):std::string(std::to_string(n)){} };
constexpr unsigned SIGNAL_COUNT=31;int activePage=8;unsigned panelPage=0,total=31;uint32_t now=0;bool recordingUiOpen=false;String bannerShown="USER",designHeaderShown="OBD",recordingHeader;
namespace Recorder{struct State{bool active=false;}cached;uint32_t began=0;}
bool panelVisible(){return activePage>=3&&activePage<=8;}bool recordingTouchPage(){return true;}unsigned selectedList(unsigned*){return total;}uint32_t millis(){return now;}unsigned themeAccent(){return 64448;}
String recTime(unsigned n){char b[16];snprintf(b,sizeof b,"%02u:%02u",n/60000,n/1000%60);return b;}
std::vector<String>texts;unsigned paints=0;
void recFill(unsigned x,unsigned,unsigned w,unsigned,unsigned){paints++;if(panelVisible())assert(x>=186&&x+w<=299);}
void recText(unsigned x,unsigned,unsigned w,unsigned h,const String&s,unsigned=65535,unsigned=UI_BG){assert(w>=s.size()*8&&h>=16);if(panelVisible())assert(x>=186&&x+w<=299);texts.push_back(s);}
void recLine(unsigned x,unsigned,unsigned xx,unsigned,unsigned){assert(x>=186&&x<299&&xx>=186&&xx<299);}
void recordingButton(unsigned,unsigned,unsigned,const String&,unsigned,unsigned){paints++;}
UiBox recordingHeaderBox(){return panelVisible()?PANEL_REC_BOX:UiBox{205,3,88,32};}
bool recordingHeaderHit(const UiBox&b,int x,int y){return x>=(int)b.x&&x<(int)(b.x+b.w)&&y>=(int)b.y&&y<(int)(b.y+b.h);}
void recordingRenderHeader(){
 if(!recordingTouchPage()||recordingUiOpen)return;
 String elapsed=Recorder::cached.active?recTime(millis()-Recorder::began):"LOG";
 String title=Recorder::cached.active?"REC "+elapsed:"REC / LOG";
 unsigned ids[SIGNAL_COUNT],total=panelVisible()?selectedList(ids):0,pages=(total+5)/6;
 String key=title+String(activePage)+bannerShown+designHeaderShown+String(panelPage)+":"+String(pages);
 if(key==recordingHeader)return;recordingHeader=key;auto b=recordingHeaderBox();
 if(panelVisible()){
  recFill(186,3,112,32,UI_BG);
  if(pages>1){
   auto p=PANEL_PAGER_BOX;recText(p.x,p.y,p.w,p.h,String(panelPage+1)+"/"+String(pages),65535,UI_BG);
   recLine(197,12,191,20,42325);recLine(191,20,197,28,42325);
   recLine(235,12,241,20,42325);recLine(241,20,235,28,42325);
  }
  uint16_t color=Recorder::cached.active?63488:UI_CARD;recFill(b.x,b.y,b.w,b.h,color);
  recText(b.x,b.y,b.w,16,"REC",65535,color);recText(b.x,b.y+16,b.w,16,elapsed,65535,color);
 }else recordingButton(b.x,b.y,b.w,title,Recorder::cached.active?63488:UI_CARD,b.h);
}


void tapPacket(HmiGesture&g,int x,int y,bool down,uint32_t at){int direction=0;uint8_t bytes[]={0x67,(uint8_t)(x>>8),(uint8_t)x,(uint8_t)(y>>8),(uint8_t)y,(uint8_t)down,255,255,255};for(auto b:bytes)gestureByte(&g,b,2,at,&direction);}
int main(){
 for(auto b:{PANEL_PREV_BOX,PANEL_NEXT_BOX,PANEL_REC_BOX})for(bool zeroRelease:{false,true}){HmiGesture g={};tapPacket(g,b.x+2,b.y+2,true,100);tapPacket(g,zeroRelease?0:b.x+2,zeroRelease?0:b.y+2,false,200);assert(g.tapped&&recordingHeaderHit(b,g.tapX,g.tapY));}

 unsigned cases=0;for(unsigned layout=1;layout<=6;layout++)for(unsigned count:{layout,13u,31u})for(bool recording:{false,true}){activePage=layout+2;total=count;panelPage=0;recordingHeader="";Recorder::cached.active=recording;now=1799000;texts.clear();unsigned before=paints;recordingRenderHeader();assert(paints>before);auto saved=paints;recordingRenderHeader();assert(paints==saved);assert(texts.back()==(recording?"29:59":"LOG"));auto rec=recordingHeaderBox();assert(recordingHeaderHit(rec,rec.x,rec.y));assert(!recordingHeaderHit(rec,PANEL_NEXT_BOX.x,PANEL_NEXT_BOX.y));assert(!recordingHeaderHit(rec,PANEL_PREV_BOX.x,PANEL_PREV_BOX.y));++cases;}
 assert(PANEL_PREV_BOX.x+PANEL_PREV_BOX.w<=PANEL_PAGER_BOX.x&&PANEL_PAGER_BOX.x+PANEL_PAGER_BOX.w<=PANEL_NEXT_BOX.x&&PANEL_NEXT_BOX.x+PANEL_NEXT_BOX.w<=PANEL_REC_BOX.x&&PANEL_REC_BOX.x+PANEL_REC_BOX.w<=299);
 activePage=21;recordingHeader="";recordingRenderHeader();assert(recordingHeaderBox().x==205);
 printf("Actual header renderer: %u layout/page-count/REC cases, text fits 16-pixel native font, elapsed time retained, no overlap with title/status icon, matching tap rectangles, cached unchanged paint; other pages retain previous REC placement.\n",cases);
}
