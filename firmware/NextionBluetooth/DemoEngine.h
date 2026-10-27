#pragma once
#include <stdint.h>
#include <string.h>
#include "Signals.h"
typedef struct {uint32_t start,cycleAt,lastAt;unsigned scenario,speed;int32_t values[SIGNAL_COUNT];uint8_t active;} DemoEngine;
// Cenários: 0=ciclo automático, 1=parado, 2=aceleração. Nunca chama transporte/OBD.
static void demoInit(DemoEngine *d,uint32_t now){memset(d,0,sizeof(*d));d->active=1;d->start=d->cycleAt=now;}
static void demoScenario(DemoEngine *d,unsigned scenario,uint32_t now){d->scenario=scenario;d->cycleAt=now;d->speed=0;}
static void demoTick(DemoEngine *d,uint32_t now){
 if(!d->active)return;uint32_t phase=(now-d->cycleAt)%32000,elapsed=now-d->cycleAt;
 unsigned v=0;
 if(d->scenario==2)v=elapsed<15000?elapsed*160/15000:160;
 else if(!d->scenario){if(phase>=4000&&phase<19000)v=(phase-4000)*160/15000;else if(phase>=19000&&phase<22000)v=160;else if(phase>=22000&&phase<30000)v=(30000-phase)*160/8000;}
 d->speed=v;d->lastAt=now;
 unsigned rpm=v?1000+(v%50)*120:850;unsigned throttle=v?650:25;
 int32_t *x=d->values;for(unsigned i=0;i<SIGNAL_COUNT;++i)x[i]=0;
 x[0]=rpm;x[1]=v;x[2]=88+(now-d->start)/30000%9;x[3]=98+(now-d->start)/20000%10;x[4]=35+v/40;
 x[5]=throttle;x[6]=v?650:180;x[7]=v?100+v/2:38;x[8]=1410+(now/1000)%8;x[9]=v?1800+v*30:420;
 x[10]=220;x[11]=650;x[12]=(now-d->start)/1000;x[13]=380;x[14]=26;x[15]=x[7]-100;
 x[16]=v?1200+v*3:500;x[17]=(int32_t)(now/500%31)-15;x[18]=18;x[19]=x[5];x[20]=x[5];x[21]=x[5];
 x[22]=v?240:0;x[23]=5;x[24]=300;x[25]=6400+v*5;x[26]=6200+v*5;x[27]=v?750+v*20:80;x[28]=100;x[29]=42;x[30]=rpm?120+rpm/20:0;
}
