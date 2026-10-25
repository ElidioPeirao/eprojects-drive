#pragma once
#include <stdint.h>
#include <string.h>
#include "PanelProfiles.h"
enum {TRIP_MAX=20,TRIP_GAP_MS=2500};
typedef struct {
 uint32_t id,observedMs,movingMs,speedSamples,maxGapMs;
 uint64_t distanceMm;
 uint16_t maxSpeed,maxRpm;int16_t maxCoolant;
 uint8_t hasCoolant,interrupted;
} TripRecord;
typedef struct {
 uint32_t magic,version,nextId,count;TripRecord rows[TRIP_MAX],pending;uint32_t checksum;
} TripStore;
typedef struct {
 TripStore store;TripRecord current;
 uint32_t lastAt,revision;unsigned lastSpeed;
 uint8_t active,hasPrevious,hold;
} TripHistory;
static void tripInit(TripHistory *t){memset(t,0,sizeof(*t));t->store.magic=0x44525450;t->store.version=1;t->store.nextId=1;}
static void tripStart(TripHistory *t){memset(&t->current,0,sizeof(t->current));t->current.id=t->store.nextId++;t->active=1;t->hasPrevious=0;t->hold=0;++t->revision;}
static void tripPause(TripHistory *t){t->hasPrevious=0;}
static void tripSpeed(TripHistory *t,int valid,unsigned speed,uint32_t at){
 if(!valid||speed>255){tripPause(t);return;}
 if(!t->active){if(t->hold)return;tripStart(t);}
 if(t->hasPrevious){
  uint32_t gap=at-t->lastAt;
  if((int32_t)gap<=0)return;
  if(gap>t->current.maxGapMs)t->current.maxGapMs=gap;
  if(gap&&gap<=TRIP_GAP_MS){
   t->current.observedMs+=gap;
   if(speed||t->lastSpeed)t->current.movingMs+=gap;
   t->current.distanceMm+=((uint64_t)(speed+t->lastSpeed)*gap*1000)/7200;
  }
 }
 if(speed>t->current.maxSpeed)t->current.maxSpeed=speed;
 ++t->current.speedSamples;t->lastSpeed=speed;t->lastAt=at;t->hasPrevious=1;
}
static void tripSensor(TripHistory *t,unsigned index,int32_t value,int valid){
 if(!t->active||!valid)return;
 if(index==0&&value>=0&&value<=20000&&value>t->current.maxRpm)t->current.maxRpm=value;
 if(index==2&&value>=-40&&value<=215){if(!t->current.hasCoolant||value>t->current.maxCoolant)t->current.maxCoolant=value;t->current.hasCoolant=1;}
}
static void tripArchive(TripHistory *t,const TripRecord *r){
 if(!r->speedSamples)return;
 unsigned count=t->store.count;if(count>=TRIP_MAX)count=TRIP_MAX-1;
 memmove(t->store.rows+1,t->store.rows,count*sizeof(TripRecord));t->store.rows[0]=*r;t->store.count=count+1;++t->revision;
}
static void tripFinish(TripHistory *t,int interrupted){
 if(t->active){t->current.interrupted=interrupted;tripArchive(t,&t->current);}
 t->active=0;t->hasPrevious=0;t->hold=1;memset(&t->store.pending,0,sizeof(TripRecord));++t->revision;
}
static void tripSeal(TripHistory *t){
 if(t->active)t->store.pending=t->current;else memset(&t->store.pending,0,sizeof(TripRecord));
 t->store.checksum=driveHash(&t->store,(unsigned)((uint8_t*)&t->store.checksum-(uint8_t*)&t->store));
}
static int tripRecordValid(const TripRecord *r){return r->maxSpeed<=255&&r->maxRpm<=20000&&r->movingMs<=r->observedMs&&(!r->hasCoolant||(r->maxCoolant>=-40&&r->maxCoolant<=215));}
static int tripLoad(TripHistory *t,const TripStore *s){
 if(s->magic!=0x44525450||s->version!=1||s->count>TRIP_MAX||!s->nextId||s->checksum!=driveHash(s,(unsigned)((const uint8_t*)&s->checksum-(const uint8_t*)s)))return 0;
 for(unsigned i=0;i<s->count;++i)if(!tripRecordValid(&s->rows[i]))return 0;
 if(!tripRecordValid(&s->pending))return 0;
 tripInit(t);t->store=*s;
 if(t->store.pending.speedSamples){TripRecord recovered=t->store.pending;recovered.interrupted=1;tripArchive(t,&recovered);memset(&t->store.pending,0,sizeof(TripRecord));}
 return 1;
}
