#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../firmware/NextionBluetooth/UiSession.h"
#include "../firmware/NextionBluetooth/HmiControl.h"
#include "../firmware/NextionBluetooth/HmiGesture.h"
#include "../firmware/NextionBluetooth/DemoEngine.h"
#include "../firmware/NextionBluetooth/TripHistory.h"
#include "../firmware/NextionBluetooth/RaceEngine.h"
#include "../firmware/NextionBluetooth/PollPlan.h"
static uint32_t randomState=0x59173011;
static uint32_t nextRandom(void){randomState=randomState*1664525U+1013904223U;return randomState;}
int main(void){
 UiSession u;uiInit(&u);assert(!uiCanDraw(&u));uiRequest(&u,3,100);uint32_t old=u.token;
 assert(!uiConfirm(&u,3,old));u.compatible=1;assert(uiConfirm(&u,3,old));
 uiProbe(&u,110);assert(uiPhysical(&u,3)==1&&uiCanDraw(&u));u.permit=0;
 // Reproduz o numero antigo tentando aparecer no Menu: a confirmacao atrasada nao habilita desenho.
 uiRequest(&u,11,120);uint32_t menu=u.token;
 assert(!uiConfirm(&u,3,old)&&!uiCanDraw(&u));assert(!uiAction(&u,old));
 assert(uiConfirm(&u,11,menu));uiProbe(&u,130);assert(uiPhysical(&u,3)==-1&&!uiCanDraw(&u));
 uiRequest(&u,11,140);menu=u.token;assert(uiConfirm(&u,11,menu));
 assert(!uiConfirm(&u,11,menu));uiProbe(&u,145);assert(uiPhysical(&u,11)==1);assert(uiCanDraw(&u));
 uiRequest(&u,16,150);uint32_t racing=u.token;
 assert(!uiConfirm(&u,11,menu)&&!uiCanDraw(&u));assert(uiConfirm(&u,16,racing));
 uiProbe(&u,160);u.compatible=0;assert(!uiPhysical(&u,16)&&!uiCanDraw(&u));u.compatible=1;
 u.token=0x7fffffff;uiRequest(&u,0,200);assert(u.token==1);assert(uiConfirm(&u,0,1));
 for(int p=0;p<26;++p){int off=uiRoute(p,0);if(uiProtectedPage(p))assert(off==0);if(p!=19)assert(uiRoute(p,1)==p);}
 assert(uiRoute(18,0)==18&&uiRoute(20,0)==20&&uiRoute(25,0)==25&&uiRoute(11,0)==0&&uiRoute(19,1)==0);
 unsigned transitions=0;
 for(unsigned i=0;i<100000;++i){
  int session=(nextRandom()>>20)&1,target=uiRoute(nextRandom()%26,session);
  uint32_t previous=u.token;uiRequest(&u,target,i);assert(!uiCanDraw(&u)&&!uiAction(&u,previous));
  assert(!uiConfirm(&u,target,previous));assert(uiConfirm(&u,target,u.token));
  uiProbe(&u,i);
  if(i%7==0){assert(uiPhysical(&u,(target+1)%26)==-1&&!uiCanDraw(&u));}
  else{assert(uiPhysical(&u,target)==1&&uiCanDraw(&u));}
  u.permit=0;++transitions;
 }
 HmiControl ctl={0};int page;
 unsigned char physical[]={0x66,11,255,255,255};
 for(unsigned i=0;i<5;++i)assert(hmiControlByte(&ctl,physical[i],&page)==(i==4?2:1));
 assert(page==11);
 unsigned char boot[]={0x88,255,255,255};
 for(unsigned i=0;i<4;++i)assert(hmiControlByte(&ctl,boot[i],&page)==(i==3?2:1));assert(page==-2);
 // Coordenadas que contêm 0x66 ou 0x88 não podem virar página/reinício.
 HmiGesture gesture={0};memset(&ctl,0,sizeof(ctl));int direction=0,swipes=0;
 unsigned char touch[]={0x67,1,0x88,0,0x66,1,255,255,255,0x67,0,0x66,0,0x66,0,255,255,255};
 for(unsigned i=0;i<sizeof(touch);++i){
  int consumed=0;
  if(!gesture.used)consumed=hmiControlByte(&ctl,touch[i],&page);
  assert(consumed!=2);
  if(!consumed){assert(gestureByte(&gesture,touch[i],1,i<9?1000:1200,&direction));if(direction){assert(direction==1);++swipes;}}
 }
 assert(swipes==1&&!gesture.used&&!ctl.used);
 for(unsigned i=0;i<5;++i)assert(hmiControlByte(&ctl,physical[i],&page)==(i==4?2:1));
 assert(page==11);
 DemoEngine d;demoInit(&d,1000);demoScenario(&d,1,1000);demoTick(&d,9000);assert(d.speed==0&&d.values[0]>0);
 demoScenario(&d,2,9000);demoTick(&d,16500);assert(d.speed==80&&d.values[1]==80);demoTick(&d,24000);assert(d.speed==160);
 demoScenario(&d,0,30000);unsigned peak=0;
 for(uint32_t at=30000;at<62000;at+=100){demoTick(&d,at);if(d.values[0]>(int32_t)peak)peak=d.values[0];assert(d.values[15]==d.values[7]-d.values[28]);}
 assert(peak>=6000);
 // Exercita Racing e viagem no simulador e restaura os snapshots reais sem alterar os stores.
 RaceEngine race={0};race.records[RACE_0100].lastMs=8000;race.records[RACE_0100].bestMs=7000;race.records[RACE_0100].runs=1;RaceStore originalRace;raceStore(&race,&originalRace);TripHistory realTrip;tripInit(&realTrip);tripSpeed(&realTrip,1,36,1000);tripSpeed(&realTrip,1,36,2000);tripFinish(&realTrip,0);tripSeal(&realTrip);TripStore originalTrip=realTrip.store;
 RaceEngine saved=race;TripHistory savedTrip=realTrip;memset(&race,0,sizeof(race));tripInit(&realTrip);raceEnable(&race,1);demoInit(&d,100000);
 for(uint32_t at=100000;at<164000;at+=100){demoTick(&d,at);raceSample(&race,1,d.speed,at);tripSpeed(&realTrip,1,d.speed,at);}
 assert(race.records[RACE_0100].lastMs>0&&realTrip.current.distanceMm>0);
 race=saved;realTrip=savedTrip;RaceStore restored;raceStore(&race,&restored);tripSeal(&realTrip);
 assert(!memcmp(&originalRace,&restored,sizeof(restored)));assert(!memcmp(&originalTrip,&realTrip.store,sizeof(originalTrip)));
 // Catalogo e suportes: os 30 bits nao mudam os indices persistidos anteriores.
 assert(SIGNAL_COUNT==31&&SIGNALS[0].pid==12&&SIGNALS[15].pid==11&&SIGNALS[30].bytes==0);
 int32_t value;char out[24];
 assert(signalDecode("41232710",16,&value)&&value==10000);signalFormat(16,value,out,sizeof(out));assert(!strcmp(out,"1000.0"));
 assert(signalDecode("410680",17,&value)&&value==0);assert(signalDecode("410600",17,&value)&&value==-1000);
 assert(signalDecode("413C1B58",25,&value)&&value==6600);signalFormat(25,value,out,sizeof(out));assert(!strcmp(out,"660.0"));
 assert(signalDecode("415E00C8",27,&value)&&value==1000);signalFormat(27,value,out,sizeof(out));assert(!strcmp(out,"10.00"));
 assert(signalDecode("413365",28,&value)&&value==101);signalFormat(28,value,out,sizeof(out));assert(!strcmp(out,"1.01"));
 uint32_t maps[3]={0xffffffff,0xffffffff,0xffffffff};assert(signalCapabilities(maps,7)==(ALL_SIGNAL_MASK&~(1UL<<30)));
 maps[1]&=~(1UL<<13);assert(!(signalCapabilities(maps,7)&(1UL<<15)));assert(!(signalCapabilities(maps,7)&(1UL<<28)));
 // Amostras de mascaras de 30 sinais, incluindo grupos altos que nao existiam antes.
 for(unsigned trial=0;trial<2000;++trial){
  uint32_t mask=(nextRandom()&ALL_SIGNAL_MASK)|1;PollPlan plan;pollReset(&plan);uint32_t seen=0;
  for(uint32_t now=0;now<10000;now+=50){
   unsigned ids[6],n=pollChoose(&plan,mask,now,trial&1?6:1,ids);
   for(unsigned i=0;i<n;++i){assert(ids[i]<SIGNAL_COUNT&&(mask&(1UL<<ids[i])));seen|=1UL<<ids[i];pollMark(&plan,ids[i],now);}
  }assert((seen&mask)==mask);
 }
 printf("PASS 1.0.11: %u transicoes, ACK atrasado, pagina errada, assinatura, offline, rollover, frames nativos; simulacao e preservacao de stores; 30 sinais e 2000 mascaras largas.\n",transitions);
 return 0;
}
