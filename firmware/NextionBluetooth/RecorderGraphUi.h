#pragma once
#include "RecorderService.h"
bool recordingUiOpen=false,recordingUiPaint=false,recordingTable=false,recordingSeekPending=false,recordingGraphRequest=false;
unsigned recordingListPage=0,recordingChannel=0,recordingIndex=0,recordingGraphDrawn=0;
uint32_t recordingId=0,recordingUiRevision=0,recordingDrawAt=0,recordingGraphRevision=0,recordingValueRevision=0,recordingSeekRevision=0,recordingViewRequest=0;
String recordingHeader="",recordingListShown[2];int recordingPreviousBin=-1,recordingCursor=-1;
String recordingCaption(){if(!recordingId)return "MINHAS GRAVACOES";bool sim=false;for(unsigned i=0;i<Recorder::cached.count;i++)if(Recorder::cached.rows[i].id==recordingId)sim=Recorder::cached.rows[i].sim;return String("Gravacao #")+recordingId+(sim?" / TESTE":" / OBD");}
String recLocalized(const char*value){String out=value;out.replace('.',',');return out;}
String recHours(uint32_t ms){String out(ms/3600000.0,1);out.replace('.',',');return out;}
bool recordingTouchPage(){return activePage>=0&&activePage!=2&&activePage!=12&&activePage!=15&&activePage!=19;}
void recText(unsigned x,unsigned y,unsigned w,unsigned h,const String&s,uint16_t color=65535,uint16_t bg=UI_BG){command("xstr "+String(x)+","+String(y)+","+String(w)+","+String(h)+",0,"+String(color)+","+String(bg)+",1,1,1,\""+safeText(s,46)+"\"");}
void recFill(unsigned x,unsigned y,unsigned w,unsigned h,uint16_t color){command("fill "+String(x)+","+String(y)+","+String(w)+","+String(h)+","+String(color));}
void recLine(unsigned x,unsigned y,unsigned xx,unsigned yy,uint16_t color){command("line "+String(x)+","+String(y)+","+String(xx)+","+String(yy)+","+String(color));}
void recCurve(unsigned x,unsigned y,unsigned xx,unsigned yy){recLine(x,y,xx,yy,themeAccent());if(y<232&&yy<232)recLine(x,y+1,xx,yy+1,themeAccent());}
void recordingButton(unsigned x,unsigned y,unsigned w,const String&s,uint16_t color,unsigned h=40){recFill(x,y,w,h,color);recText(x+2,y+2,w-4,h-4,s,65535,color);}
void recLarge(const UiBox&box,const String&s){
 recFill(box.x,box.y,box.w,box.h,UI_CARD);const DigitSet*g=nullptr;unsigned width=0;
 for(unsigned i=3;i<DIGIT_COUNT;i++){unsigned n=0;for(unsigned k=0;k<s.length();k++)n+=s[k]=='.'?DIGITS[i].dot:DIGITS[i].w;if(n<=box.w&&DIGITS[i].h<=box.h){g=&DIGITS[i];width=n;break;}}
 if(!g){recText(box.x,box.y,box.w,box.h,s,65535,UI_CARD);return;}
 unsigned x=box.x+(box.w-width)/2,y=box.y+(box.h-g->h)/2;
 for(unsigned k=0;k<s.length();k++){char c=s[k];unsigned glyph=c=='.'?10:c=='-'?11:c-'0';if(glyph>11)continue;if(c=='.')drawDecimal(x,y,*g);else picture(x,y,g->first+glyph);x+=c=='.'?g->dot:g->w;}
}
String recTime(uint32_t ms){char s[16];snprintf(s,sizeof(s),"%02lu:%02lu",(unsigned long)(ms/60000),(unsigned long)(ms/1000%60));return s;}
String recTimePrecise(uint32_t ms){return recTime(ms)+","+String(ms/100%10);}
void recTimeLarge(unsigned x,unsigned y,uint32_t ms){char m[12],s[8];snprintf(m,sizeof(m),"%02lu",(unsigned long)(ms/60000));snprintf(s,sizeof(s),"%02lu",(unsigned long)(ms/1000%60));recLarge({(uint16_t)x,(uint16_t)y,44,40},m);recFill(x+47,y+12,3,3,65535);recFill(x+47,y+25,3,3,65535);recLarge({(uint16_t)(x+55),(uint16_t)y,44,40},s);}
void recordingInvalidate(){recordingUiPaint=false;recordingGraphDrawn=0;recordingPreviousBin=-1;recordingCursor=-1;recordingValueRevision=0;recordingGraphRevision=0;recordingListShown[0]=recordingListShown[1]="";dirty=true;}
void recordingOpen(){recordingUiOpen=true;recordingListPage=recordingChannel=recordingIndex=0;recordingId=0;recordingTable=false;recordingSeekPending=false;recordingGraphRequest=false;indicatorOpen=false;recordingInvalidate();}
void recordingRequestView(){Recorder::Job j;j.op=Recorder::READ;j.duration=++recordingViewRequest;j.id=recordingId;j.index=recordingIndex;if(!Recorder::submit(j))Recorder::feedback("Aguarde o armazenamento e tente novamente.");recordingValueRevision=0;dirty=true;}
void recordingRequestGraph(){recordingGraphRequest=true;recordingGraphDrawn=0;recordingPreviousBin=-1;recordingGraphRevision=0;dirty=true;}
bool recordingGraphReady(){auto&g=Recorder::cachedGraph;return g.ready&&g.id==recordingId&&g.channel==recordingChannel;}
bool recordingNeedsFrame(){return recordingUiOpen&&recordingId&&!recordingTable&&(recordingGraphRequest||(recordingGraphReady()&&Recorder::cachedGraph.ok&&recordingGraphDrawn<DriveRec::GRAPH_BINS));}
void recordingListRender(bool first){
 using namespace Recorder;
 recText(10,37,460,25,cached.message[0]?String(cached.message):cached.active?"Gravando / para automaticamente em 30 min":recHours(cached.totalMs)+" h salvas / historico de ate 12 h",cached.ready?38066:63488);
 for(unsigned row=0;row<2;row++){int at=(int)cached.count-1-(int)(recordingListPage*2+row);unsigned y=72+row*84;String key=at>=0?String(cached.rows[at].id)+":"+String(cached.rows[at].duration)+":"+String(cached.rows[at].samples)+":"+String(cached.rows[at].active):"vazio";
  if(!first&&key==recordingListShown[row])continue;recordingListShown[row]=key;recFill(10,y,460,78,UI_CARD);
  if(at<0){recText(20,y+20,440,36,row==0&&!cached.count?"Nenhuma gravacao salva":"",38066,UI_CARD);continue;}
  auto&s=cached.rows[at];recText(20,y+3,430,24,String("#")+s.id+(s.sim?" / MODO TESTE":" / VEICULO")+(s.active?" / REC":""),s.active?63488:themeAccent(),UI_CARD);
  recText(20,y+35,310,32,String(s.channels)+" sensores / "+String(s.samples)+" pontos",65535,UI_CARD);recTimeLarge(350,y+30,s.duration);
 }
 recText(10,240,460,25,String("Pagina ")+String(recordingListPage+1)+" / "+String(max(1U,(cached.count+1)/2))+"   Toque uma gravacao para abrir",38066);
 bool stop=Recorder::cached.active||Recorder::pendingStart;recordingButton(10,272,140,stop?"PARAR REC":"REC",stop?63488:themeAccent());recordingButton(158,272,92,"<",UI_CARD);recordingButton(258,272,92,">",UI_CARD);recordingButton(358,272,112,"FECHAR",UI_CARD);
}
void recordingGraphBase(){
 recFill(0,72,480,198,UI_BG);recFill(12,74,224,60,UI_CARD);recFill(244,74,222,60,UI_CARD);recText(244,74,222,20,"INSTANTE SELECIONADO",38066,UI_CARD);
 recFill(70,154,396,79,UI_CARD);for(unsigned n=0;n<3;n++)recLine(70,154+n*39,465,154+n*39,UI_LINE);for(unsigned n=0;n<5;n++)recLine(70+n*98,154,70+n*98,232,UI_LINE);
 recordingGraphDrawn=0;recordingPreviousBin=-1;recordingCursor=-1;recordingValueRevision=0;auto&g=Recorder::cachedGraph;
 if(recordingGraphReady()&&g.ok&&g.validCount){char a[24],b[24],c[24];unsigned id=g.header.ids[recordingChannel];signalFormat(id,g.low,a,sizeof(a));signalFormat(id,g.high,b,sizeof(b));signalFormat(id,g.mean,c,sizeof(c));recText(8,135,152,18,String("MIN ")+recLocalized(a),38066);recText(164,135,152,18,String("MAX ")+recLocalized(b),38066);recText(320,135,152,18,String("MED ")+recLocalized(c),38066);auto range=DriveRec::graphRange(g.low,g.high);signalFormat(id,(int32_t)range.high,b,sizeof(b));signalFormat(id,(int32_t)range.low,a,sizeof(a));recText(2,155,64,18,recLocalized(b),38066);recText(2,214,64,18,recLocalized(a),38066);}
 else recText(70,179,396,28,recordingGraphReady()?"Sem leituras validas":"Carregando grafico...",38066,UI_CARD);
 bool gaps=false;if(recordingGraphReady())for(auto&bin:g.bins)gaps|=bin.gap;uint32_t duration=recordingGraphReady()?g.duration:0;recText(70,246,65,22,"00:00",38066);recText(136,246,260,22,gaps?"Toque / vermelho: sem leitura":"Toque no grafico para consultar",38066);recText(398,246,70,22,recTimePrecise(duration),38066);
}
void recordingGraphPart(){
 using namespace DriveRec;auto&g=Recorder::cachedGraph;if(!recordingGraphReady()||!g.ok||!g.validCount){recordingGraphDrawn=GRAPH_BINS;return;}auto range=graphRange(g.low,g.high);unsigned end=min(recordingGraphDrawn+8,GRAPH_BINS);
 for(unsigned n=recordingGraphDrawn;n<end;n++){auto&b=g.bins[n];unsigned x=70+n*395/(GRAPH_BINS-1);if(b.gap){recLine(x,235,x,238,63488);recordingPreviousBin=-1;}if(!b.count)continue;
  if(recordingPreviousBin>=0){auto&p=g.bins[recordingPreviousBin];if(p.lastValid&&b.firstValid&&!p.gap&&!b.gap&&(uint32_t)(b.firstTime100-p.lastTime100)*100<=INTERVAL*2)recCurve(70+recordingPreviousBin*395/(GRAPH_BINS-1),graphY(p.last,range),x,graphY(b.first,range));}
  recLine(x,graphY(b.high,range),x,graphY(b.low,range),themeAccent());if(x<465)recLine(x+1,graphY(b.high,range),x+1,graphY(b.low,range),themeAccent());recordingPreviousBin=n;
 }recordingGraphDrawn=end;
}
void recordingValueRender(){
 auto&v=Recorder::cachedView;bool valid=!recordingSeekPending&&v.ok&&v.id==recordingId&&v.index==recordingIndex;uint32_t key=v.revision^(valid?0:0x80000000)^(recordingSeekPending?0x40000000:0);if(recordingValueRevision==key)return;recordingValueRevision=key;
 if(recordingTable){unsigned first=recordingChannel/3*3;for(unsigned row=0;row<3;row++){unsigned slot=first+row,y=76+row*58;recFill(10,y,460,54,UI_CARD);if(!valid||slot>=v.header.count)continue;unsigned id=v.header.ids[slot];recText(16,y+2,194,22,SIGNALS[id].label,themeAccent(),UI_CARD);recText(16,y+26,194,22,String(SIGNALS[id].unit)+((v.record.valid&(1U<<slot))&&!(v.record.fresh&(1U<<slot))?" / repetida":""),38066,UI_CARD);if(v.record.valid&(1U<<slot)){char b[24];signalFormat(id,v.record.values[slot],b,sizeof(b));recLarge({220,(uint16_t)(y+7),242,40},b);}else recText(220,y+7,242,40,"SEM LEITURA",38066,UI_CARD);}recText(10,249,460,20,valid?String("Instante ")+recTimePrecise((uint32_t)v.record.elapsed100*100):"Carregando valores...",38066);return;}
 if(valid&&recordingChannel<v.header.count){unsigned id=v.header.ids[recordingChannel];if(v.record.valid&(1U<<recordingChannel)){char b[24];signalFormat(id,v.record.values[recordingChannel],b,sizeof(b));recLarge({12,74,224,60},b);}else{recFill(12,74,224,60,UI_CARD);recText(12,74,224,60,"SEM LEITURA",38066,UI_CARD);}
  recTimeLarge(266,94,(uint32_t)v.record.elapsed100*100);recText(372,94,90,20,String(",")+String(v.record.elapsed100%10)+" s",65535,UI_CARD);recText(372,116,90,18,(v.record.valid&(1U<<recordingChannel))&&!(v.record.fresh&(1U<<recordingChannel))?"REPETIDO":"",38066,UI_CARD);
  if(recordingCursor>=0)recFill(recordingCursor>2?recordingCursor-2:0,239,5,6,UI_BG);auto&g=Recorder::cachedGraph;unsigned x=70;if(recordingGraphReady()&&g.duration)x+=min(395UL,(unsigned long)((uint64_t)v.record.elapsed100*100*395/g.duration));recLine(x,239,x,244,65535);recordingCursor=x;
 }else{recFill(12,74,224,60,UI_CARD);recText(12,74,224,60,recordingSeekPending?"BUSCANDO...":v.id==recordingId&&v.request==recordingViewRequest?"SEM REGISTROS":"CARREGANDO...",38066,UI_CARD);}
}
void recordingRender(){
 using namespace Recorder;poll();bool first=!recordingUiPaint;if(first){command("tsw 255,0");command("vis 255,0");recFill(0,0,480,320,UI_BG);recordingUiPaint=true;recText(12,4,400,28,recordingCaption(),themeAccent());recordingButton(428,2,42,"X",UI_CARD,32);}
 if(!recordingId){recordingListRender(first);recordingDrawAt=millis();return;}
 if(recordingSeekPending&&cachedView.request==recordingViewRequest&&cachedView.id==recordingId){recordingIndex=cachedView.index;recordingSeekPending=false;recordingValueRevision=0;}
 if(recordingGraphRequest){Recorder::Job j;j.op=Recorder::GRAPH;j.id=recordingId;j.index=recordingChannel;if(submit(j))recordingGraphRequest=false;}
 const DriveRec::Header*h=cachedView.ok&&cachedView.id==recordingId?&cachedView.header:recordingGraphReady()?&cachedGraph.header:nullptr;
 if(first||(!recordingTable&&recordingGraphReady()&&recordingGraphRevision!=cachedGraph.revision)){
  recordingButton(10,38,42,"<",UI_CARD,32);recordingButton(428,38,42,">",UI_CARD,32);String caption="Carregando...";if(h&&recordingChannel<h->count){unsigned id=h->ids[recordingChannel];caption=recordingTable?String("VALORES ")+String(recordingChannel/3*3+1)+" - "+String(min((unsigned)h->count,recordingChannel/3*3+3)):String(SIGNALS[id].label)+" / "+SIGNALS[id].unit;}recText(58,38,364,32,caption,themeAccent(),UI_CARD);
  recordingButton(10,272,72,"LISTA",UI_CARD);recordingButton(90,272,108,"< TEMPO",UI_CARD);recordingButton(206,272,108,"TEMPO >",UI_CARD);recordingButton(322,272,148,recordingTable?"GRAFICO":"VALORES",themeAccent());
  if(!recordingTable){recordingGraphBase();if(recordingGraphReady())recordingGraphRevision=cachedGraph.revision;}else{recordingValueRevision=0;recordingValueRender();}recordingDrawAt=millis();return;
 }
 if(recordingTable&&h&&recordingGraphRevision!=cachedView.revision){recText(58,38,364,32,String("VALORES ")+String(recordingChannel/3*3+1)+" - "+String(min((unsigned)h->count,recordingChannel/3*3+3)),themeAccent(),UI_CARD);recordingGraphRevision=cachedView.revision;}
 if(!recordingTable&&recordingGraphDrawn<DriveRec::GRAPH_BINS)recordingGraphPart();recordingValueRender();recordingDrawAt=millis();
}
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

void recordingStep(int amount){recordingSeekPending=false;unsigned count=0;for(unsigned i=0;i<Recorder::cached.count;i++)if(Recorder::cached.rows[i].id==recordingId)count=Recorder::cached.rows[i].samples;if(!count)return;int next=(int)recordingIndex+amount;if(next<0)next=0;if((unsigned)next>=count)next=count-1;recordingIndex=next;recordingRequestView();}
bool recordingSwipe(int direction){if(!recordingUiOpen||!recordingId)return false;recordingStep(direction>0?12:-12);return true;}
bool recordingTap(int x,int y){
 if(!recordingUiOpen){
  if(panelVisible()){
   unsigned ids[SIGNAL_COUNT];unsigned total=selectedList(ids);
   if(total>6&&(recordingHeaderHit(PANEL_PREV_BOX,x,y)||recordingHeaderHit(PANEL_NEXT_BOX,x,y))){
    handle(String("DO:")+String(uiSession.token)+":"+(recordingHeaderHit(PANEL_PREV_BOX,x,y)?"UI:PREV":"UI:NEXT"));return true;
   }
  }
  auto b=recordingHeaderBox();if(recordingTouchPage()&&recordingHeaderHit(b,x,y)){recordingOpen();return true;}return false;
 }
 if(x>=428&&y<36){recordingUiOpen=false;navigate(UI_PAGES[activePage],activePage);return true;}
 if(!recordingId){
  if(y>=272){if(x<150){if(Recorder::cached.active||Recorder::pendingStart)Recorder::stop();else Recorder::start();}else if(x<250){if(recordingListPage)--recordingListPage;}else if(x<350){if((recordingListPage+1)*2<Recorder::cached.count)++recordingListPage;}else{recordingUiOpen=false;navigate(UI_PAGES[activePage],activePage);return true;}}
  else if(y>=72&&y<234){unsigned row=(y-72)/84;int at=(int)Recorder::cached.count-1-(int)(recordingListPage*2+row);if(at>=0&&row<2&&!Recorder::cached.rows[at].active){recordingId=Recorder::cached.rows[at].id;recordingIndex=recordingChannel=0;recordingTable=false;recordingInvalidate();recordingRequestView();recordingRequestGraph();}}
 }else if(y>=38&&y<70&&(x<52||x>=428)){
  unsigned count=Recorder::cachedView.id==recordingId?Recorder::cachedView.header.count:0;if(!count&&recordingGraphReady())count=Recorder::cachedGraph.header.count;if(!count)return true;if(recordingTable){unsigned pages=(count+2)/3,page=recordingChannel/3;recordingChannel=((x<52?(page+pages-1)%pages:(page+1)%pages)*3);}else recordingChannel=x<52?(recordingChannel+count-1)%count:(recordingChannel+1)%count;recordingInvalidate();if(!recordingTable)recordingRequestGraph();
 }else if(y>=272){if(x<82){recordingId=0;recordingSeekPending=false;recordingGraphRequest=false;recordingInvalidate();}else if(x<198)recordingStep(-1);else if(x<314)recordingStep(1);else{recordingTable=!recordingTable;recordingInvalidate();if(!recordingTable)recordingRequestGraph();}}
 else if(!recordingTable&&x>=70&&x<=465&&y>=154&&y<=244&&recordingGraphReady()&&Recorder::cachedGraph.ok){Recorder::Job j;j.op=Recorder::SEEK;j.duration=++recordingViewRequest;j.id=recordingId;j.index=(uint64_t)(x-70)*Recorder::cachedGraph.duration/395;if(Recorder::submit(j)){recordingSeekPending=true;recordingSeekRevision=Recorder::cachedView.revision;recordingValueRevision=0;}}
 dirty=true;return true;
}
