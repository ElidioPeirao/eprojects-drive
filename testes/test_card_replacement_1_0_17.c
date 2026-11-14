#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../firmware/NextionBluetooth/CardReplacement.h"
#include "../firmware/NextionBluetooth/HmiGesture.h"
static uint32_t randomState=678910;
static uint32_t randomNext(void){randomState=randomState*1664525U+1013904223U;return randomState;}
static void packet(HmiGesture *g,int panel,int x,int y,int pressed,uint32_t now){
 uint8_t p[]={0x67,(uint8_t)(x>>8),(uint8_t)x,(uint8_t)(y>>8),(uint8_t)y,(uint8_t)pressed,255,255,255};int direction=0;
 for(unsigned i=0;i<9;++i)assert(gestureByte(g,p[i],panel,now,&direction));
}
int main(void){
 unsigned cases=0;ProfileStore profiles;profilesInit(&profiles);
 for(unsigned n=1;n<=PANEL_MAX;++n)for(unsigned trial=0;trial<30;++trial){
  PanelExperience p;experienceDefaults(&p);
  for(unsigned i=SIGNAL_COUNT-1;i>0;--i){unsigned k=randomNext()%(i+1);uint8_t temp=p.order[i];p.order[i]=p.order[k];p.order[k]=temp;}
  uint32_t mask=0;for(unsigned i=0;i<n;++i)mask|=1UL<<p.order[i];
  for(unsigned at=0;at<n;++at)for(unsigned target=0;target<SIGNAL_COUNT;++target){
   unsigned old=p.order[at];PanelExperience original=p,changed=p;uint32_t next=mask;
   int allowed=target==old||!(mask&(1UL<<target));
   assert(!!cardReplace(&changed,&next,old,target,1,ALL_SIGNAL_MASK,ALL_SIGNAL_MASK)==allowed);
   if(allowed){
    unsigned before[SIGNAL_COUNT],after[SIGNAL_COUNT];assert(experienceList(&original,mask,before)==n);assert(experienceList(&changed,next,after)==n);
    for(unsigned i=0;i<n;++i)assert(after[i]==(i==at?target:before[i]));
    assert(experienceEntryValid(&changed));assert(signalCount(next)==n);
    assert(!memcmp(changed.alerts,original.alerts,sizeof(changed.alerts))&&changed.accent==original.accent);
    profilesInit(&profiles);assert(profileSave(&profiles,0,"TESTE",mask));assert(profileSetSignals(&profiles,0,next));profilesSeal(&profiles);assert(profilesValid(&profiles)&&profiles.slots[0].mask==next);
   }else assert(next==mask&&!memcmp(&original,&changed,sizeof(changed)));
   ++cases;
  }
 }
 PanelExperience p;experienceDefaults(&p);PanelExperience original=p;uint32_t mask=3;
 assert(!cardReplace(&p,&mask,0,7,1,ALL_SIGNAL_MASK,0));assert(mask==3&&!memcmp(&p,&original,sizeof(p)));
 assert(!cardReplace(&p,&mask,0,7,1,0,ALL_SIGNAL_MASK));
 assert(!cardReplace(&p,&mask,0,7,0,ALL_SIGNAL_MASK,ALL_SIGNAL_MASK));
 assert(!cardReplace(&p,&mask,SIGNAL_COUNT,7,1,ALL_SIGNAL_MASK,ALL_SIGNAL_MASK));
 assert(!cardReplace(&p,&mask,0,SIGNAL_COUNT,1,ALL_SIGNAL_MASK,ALL_SIGNAL_MASK));
 assert(cardReplace(&p,&mask,0,0,1,0,0)&&mask==3);
 HmiGesture g={0};packet(&g,1,100,100,1,1000);assert(gesturePressPacket(&g));
 gestureDrag(&g,100,100,2950);assert(!gestureHold(&g,2999));assert(gestureHold(&g,3000));assert(!gestureHold(&g,3100));
 packet(&g,1,100,100,0,3200);assert(!g.tapped&&!g.longEvent&&!gesturePressPacket(&g));
 packet(&g,1,100,100,1,4000);packet(&g,1,100,100,0,6000);assert(g.longEvent&&!g.tapped);
 packet(&g,1,100,100,1,7000);gestureDrag(&g,125,100,7050);gestureDrag(&g,100,100,8950);assert(!gestureHold(&g,9000));packet(&g,1,100,100,0,9001);assert(!g.longEvent&&!g.tapped);
 packet(&g,1,100,100,1,10000);assert(!gestureHold(&g,12000));gestureDrag(&g,100,100,11000);assert(!gestureHold(&g,12000));
 packet(&g,1,100,100,1,0xffffff00U);gestureDrag(&g,100,100,1694);assert(gestureHold(&g,1744));
 packet(&g,1,100,100,0,1800);assert(!g.tapped);
 packet(&g,1,100,100,1,20000);packet(&g,1,100,100,0,20100);assert(g.tapped&&!g.longEvent);
 g.packet[8]=0;assert(!gesturePressPacket(&g));
 printf("PASS: %u substituicoes; ordem e perfil preservados; suporte, duplicatas e toque de 2000ms.\n",cases);
 return 0;
}
