#pragma once
#include <stdint.h>
#include <string.h>
#include "PanelProfiles.h"
enum {ECO_PAIR_MAX_GAP=2500,ECO_PAIR_MAX_SKEW=1500};
typedef struct {uint32_t tankMl,priceCents,referenceKmLCenti;uint8_t enabled,unit;uint8_t reserved[2];} EconomyConfig;
typedef struct {uint64_t distanceMm,fuelUl,observedMs;uint32_t pairs,gaps;} EconomyTotals;
typedef struct {uint32_t magic,version;EconomyConfig config;EconomyTotals totals;uint32_t checksum;} EconomyStore;
typedef struct {EconomyTotals totals;uint32_t at,speedAt,fuelAt;unsigned speed;int32_t rate;uint32_t distanceRemainder,fuelRemainder;uint8_t previous;} EconomyRuntime;
static void economyInit(EconomyStore *s){memset(s,0,sizeof(*s));s->magic=0x45434f4e;s->version=1;}
static int economyConfigValid(const EconomyConfig *c){return c->tankMl<=500000&&c->priceCents<=100000&&c->referenceKmLCenti<=10000&&c->enabled<=1&&c->unit<=1;}
static int economyTotalsValid(const EconomyTotals *t){return t->distanceMm<10000000000000ULL&&t->fuelUl<100000000000000ULL&&t->observedMs<1000000000000ULL;}
static void economySeal(EconomyStore *s){s->checksum=driveHash(s,(unsigned)((uint8_t*)&s->checksum-(uint8_t*)s));}
static int economyValid(const EconomyStore *s){return s->magic==0x45434f4e&&s->version==1&&economyConfigValid(&s->config)&&economyTotalsValid(&s->totals)&&s->checksum==driveHash(s,(unsigned)((const uint8_t*)&s->checksum-(const uint8_t*)s));}
static void economyRuntime(EconomyRuntime *r,const EconomyTotals *t){memset(r,0,sizeof(*r));if(t)r->totals=*t;}
static void economyPause(EconomyRuntime *r){r->previous=0;}
static int economyFresh(uint32_t speedAt,uint32_t fuelAt,uint32_t now){
 uint32_t a=now-speedAt,b=now-fuelAt,skew=a>b?a-b:b-a;
 return a<=ECO_PAIR_MAX_GAP&&b<=ECO_PAIR_MAX_GAP&&skew<=ECO_PAIR_MAX_SKEW;
}
static int economyPair(EconomyRuntime *r,unsigned speed,uint32_t speedAt,int32_t rate,uint32_t fuelAt,uint32_t now,int valid){
 uint32_t ageS=now-speedAt,ageF=now-fuelAt;
 if(!valid||speed>255||rate<0||rate>327675||!economyFresh(speedAt,fuelAt,now)){economyPause(r);return 0;}
 if(r->previous&&(speedAt==r->speedAt||fuelAt==r->fuelAt))return 0;
 uint32_t at=ageS<ageF?speedAt:fuelAt;
 if(r->previous){
  uint32_t gap=at-r->at;if((int32_t)gap<=0)return 0;
  if(gap<=ECO_PAIR_MAX_GAP){
   uint64_t a=(uint64_t)(speed+r->speed)*gap*1000+r->distanceRemainder;
   r->totals.distanceMm+=a/7200;r->distanceRemainder=a%7200;
   uint64_t b=(uint64_t)(rate+r->rate)*gap+r->fuelRemainder;
   r->totals.fuelUl+=b/720;r->fuelRemainder=b%720;r->totals.observedMs+=gap;++r->totals.pairs;
  }else ++r->totals.gaps;
 }
 r->previous=1;r->at=at;r->speedAt=speedAt;r->fuelAt=fuelAt;r->speed=speed;r->rate=rate;return 1;
}
static int economyAverage(const EconomyRuntime *r,uint32_t *kmLCenti){
 if(r->totals.distanceMm<1000000||r->totals.fuelUl<20000||r->totals.observedMs<30000)return 0;
 uint64_t n=r->totals.distanceMm*100/r->totals.fuelUl;if(!n||n>100000)return 0;*kmLCenti=(uint32_t)n;return 1;
}
static int economyInstant(unsigned speed,int32_t rate,unsigned unit,uint32_t *value){
 if(!speed||speed>255||rate<=0||rate>327675)return 0;
 uint64_t n=unit?(uint64_t)rate*100/speed:(uint64_t)speed*10000/(unsigned)rate;if(n>999999)return 0;*value=(uint32_t)n;return 1;
}
static int economyRange(const EconomyConfig *c,int32_t level,uint32_t average,uint32_t *km,uint32_t *remainingMl){
 if(!c->tankMl||level<0||level>1000||!average)return 0;
 uint64_t ml=(uint64_t)c->tankMl*(unsigned)level/1000;
 *remainingMl=(uint32_t)ml;uint64_t range=ml*average/100000;if(range>999999)return 0;*km=(uint32_t)range;return 1;
}
static int economyCost(const EconomyConfig *c,uint32_t average,uint32_t *centsPer100Km){
 if(!c->priceCents||!average)return 0;
 uint64_t n=(uint64_t)c->priceCents*10000/average;if(n>99999999)return 0;*centsPer100Km=(uint32_t)n;return 1;
}
