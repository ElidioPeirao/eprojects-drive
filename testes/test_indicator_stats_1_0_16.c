#include <assert.h>
#include <stdint.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "../firmware/NextionBluetooth/IndicatorStats.h"
#include "../firmware/NextionBluetooth/HmiGesture.h"
#include "../firmware/NextionBluetooth/Signals.h"

static int packet(HmiGesture *g,int panel,int x,int y,int pressed,uint32_t at){
 uint8_t p[]={0x67,(uint8_t)(x>>8),(uint8_t)x,(uint8_t)(y>>8),(uint8_t)y,(uint8_t)pressed,255,255,255};
 int direction=0;
 for(unsigned i=0;i<sizeof(p);++i)assert(gestureByte(g,p[i],panel,at,&direction));
 return direction;
}
int main(void){
 IndicatorStats s={0};char value[32];
 indicatorMean(&s,2,value,sizeof(value));assert(!strcmp(value,"---"));
 assert(!indicatorSample(&s,999,0)&&!s.count);
 assert(indicatorSample(&s,870,1)&&s.low==870&&s.high==870&&s.count==1);
 indicatorSample(&s,871,1);indicatorSample(&s,901,1);indicatorSample(&s,0,1);
 assert(s.low==0&&s.high==901&&s.sum==2642&&s.count==4);
 indicatorMean(&s,0,value,sizeof(value));assert(!strcmp(value,"660.5"));
 indicatorClear(&s);indicatorSample(&s,90,1);indicatorSample(&s,110,1);
 indicatorMean(&s,2,value,sizeof(value));assert(!strcmp(value,"1.00"));
 indicatorClear(&s);indicatorSample(&s,-90,1);indicatorSample(&s,-110,1);
 indicatorMean(&s,2,value,sizeof(value));assert(!strcmp(value,"-1.00"));
 indicatorClear(&s);indicatorSample(&s,-1,1);indicatorSample(&s,1,1);
 indicatorMean(&s,2,value,sizeof(value));assert(!strcmp(value,"0.00"));
 s.low=s.high=INT32_MIN;s.count=UINT32_MAX-1;s.sum=(int64_t)INT32_MIN*(UINT32_MAX-1);
 assert(indicatorSample(&s,INT32_MIN,1)&&s.count==UINT32_MAX&&s.sum==(int64_t)INT32_MIN*UINT32_MAX);
 IndicatorStats saturated=s;assert(!indicatorSample(&s,INT32_MAX,1)&&!memcmp(&s,&saturated,sizeof(s)));
 indicatorClear(&s);int32_t low=INT32_MAX,high=INT32_MIN;int64_t sum=0;
 uint32_t rng=918273;
 for(unsigned i=0;i<200000;++i){
  rng=rng*1664525U+1013904223U;int32_t v=(int32_t)(rng%200000)-100000;int valid=i%11!=0;
  if(valid){if(v<low)low=v;if(v>high)high=v;sum+=v;}
  indicatorSample(&s,v,valid);assert(s.sum==sum);if(s.count)assert(s.low==low&&s.high==high);
 }
 // Os trinta indicadores usam a mesma logica, sem misturar simulacao e sessao real.
 IndicatorStats real[SIGNAL_COUNT]={0},demo[SIGNAL_COUNT]={0};
 for(unsigned i=0;i<SIGNAL_COUNT;++i){indicatorSample(&real[i],100+i,1);indicatorSample(&demo[i],900+i,1);}
 IndicatorStats original[SIGNAL_COUNT];memcpy(original,real,sizeof(real));
 for(unsigned i=0;i<SIGNAL_COUNT;++i)indicatorClear(&demo[i]);
 assert(!memcmp(original,real,sizeof(real)));
 indicatorClear(&real[7]);assert(!real[7].count&&real[0].count==1);
 unsigned positions=0;
 for(int page=3;page<=8;++page)for(int y=0;y<320;++y)for(int x=0;x<480;++x){
  int expected=-1;for(int i=0;i<page-2;++i){IndicatorBox b=INDICATOR_CARDS[page-3][i];if(x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h)expected=i;}
  assert(indicatorCardAt(page,x,y)==expected);++positions;
 }
 assert(indicatorCardAt(2,50,50)==-1&&indicatorCardAt(9,50,50)==-1);
 assert(indicatorPopupAt(450,60)==INDICATOR_CLOSE&&indicatorPopupAt(80,250)==INDICATOR_CLOSE);
 assert(indicatorPopupAt(400,250)==INDICATOR_RESET&&indicatorPopupAt(200,150)==INDICATOR_IGNORE);
 HmiGesture g={0};
 assert(!packet(&g,1,100,100,1,100));assert(!packet(&g,1,104,102,0,180));assert(g.tapped&&g.tapX==100&&g.tapY==100);
 assert(!packet(&g,1,400,100,1,1000));assert(packet(&g,1,150,100,0,1200)==1&&!g.tapped);
 packet(&g,1,100,100,1,2000);gestureDrag(&g,190,100,2050);gestureDrag(&g,100,100,2100);packet(&g,1,100,100,0,2150);assert(!g.tapped);
 packet(&g,1,100,100,1,3000);gestureDrag(&g,101,100,3050);packet(&g,1,0,0,0,3090);assert(g.tapped); // Release zerado dos Basic.
 packet(&g,1,100,100,1,4000);packet(&g,1,100,100,0,4900);assert(!g.tapped);
 packet(&g,1,100,290,1,5000);packet(&g,1,100,290,0,5100);assert(!g.tapped);
 packet(&g,0,100,100,1,6000);packet(&g,0,100,100,0,6100);assert(!g.tapped);
 packet(&g,1,100,100,1,0xfffffff0U);packet(&g,1,100,100,0,70);assert(g.tapped);
 printf("PASS: 200000 amostras; %u coordenadas; 30 indicadores; isolamento, reset, sinais e gestos.\n",positions);
 return 0;
}
