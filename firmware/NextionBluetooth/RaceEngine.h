#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
enum { RACE_060=0,RACE_0100,RACE_100200,RACE_EIGHTH,RACE_QUARTER,RACE_COUNT };
#define RACE_GAP_MS 1200U
#define RACE_MAX_MS 120000U
typedef struct {uint32_t lastMs,bestMs,lastTrap10,bestTrap10,runs;} RaceRecord;
typedef struct {
 RaceRecord records[RACE_COUNT];
 uint32_t revision,lastAt,zeroAt,launchAt,rollingAt,lastSplit[RACE_COUNT];
 unsigned enabled,valid,ready,running,rolling,zeroCount,lastSpeed,reason;
 double distance,gForce;
} RaceEngine;
typedef struct {uint32_t magic,version;RaceRecord records[RACE_COUNT];uint32_t checksum;} RaceStore;
static uint32_t raceChecksum(const RaceStore *s){
 const uint8_t *p=(const uint8_t*)s;uint32_t h=2166136261U;
 for(unsigned i=0;i<offsetof(RaceStore,checksum);++i){h^=p[i];h*=16777619U;}return h;
}
static void raceStore(const RaceEngine *r,RaceStore *s){
 memset(s,0,sizeof(*s));s->magic=0x45505243;s->version=1;memcpy(s->records,r->records,sizeof(s->records));s->checksum=raceChecksum(s);
}
static int raceLoad(RaceEngine *r,const RaceStore *s){
 if(s->magic!=0x45505243||s->version!=1||s->checksum!=raceChecksum(s))return 0;
 for(unsigned i=0;i<RACE_COUNT;++i){
  const RaceRecord *v=&s->records[i];
  if(v->lastMs>RACE_MAX_MS||v->bestMs>v->lastMs||v->lastTrap10>2550||v->bestTrap10>2550)return 0;
  if((v->runs==0)!=(v->lastMs==0)||(v->lastMs==0)!=(v->bestMs==0))return 0;
 }
 memcpy(r->records,s->records,sizeof(r->records));return 1;
}
static void raceInvalidate(RaceEngine *r,unsigned reason){
 r->valid=r->ready=r->running=r->rolling=r->zeroCount=0;r->reason=reason;r->gForce=0;
}
static void raceEnable(RaceEngine *r,int enabled){
 raceInvalidate(r,0);r->enabled=enabled?1:0;
 memset(r->lastSplit,0,sizeof(r->lastSplit));r->distance=0;
}
static void raceRecord(RaceEngine *r,unsigned metric,uint32_t ms,unsigned trap10){
 if(metric>=RACE_COUNT||ms==0||ms>RACE_MAX_MS)return;
 RaceRecord *p=&r->records[metric];p->lastMs=ms;p->lastTrap10=trap10;
 if(!p->bestMs||ms<p->bestMs){p->bestMs=ms;p->bestTrap10=trap10;}
 if(p->runs!=UINT32_MAX)++p->runs;
 r->lastSplit[metric]=ms;++r->revision;
}
static uint32_t raceCross(uint32_t before,unsigned a,uint32_t dt,unsigned b,unsigned target){
 return before+(uint32_t)(((uint64_t)dt*(target-a))/(b-a));
}
static void raceTick(RaceEngine *r,uint32_t now){
 if(!r->enabled)return;
 if(r->valid&&(uint32_t)(now-r->lastAt)>RACE_GAP_MS)raceInvalidate(r,1);
 if(r->running&&(uint32_t)(now-r->launchAt)>RACE_MAX_MS){r->running=0;r->reason=2;}
 if(r->rolling&&(uint32_t)(now-r->rollingAt)>RACE_MAX_MS)r->rolling=0;
}
static void raceSample(RaceEngine *r,int valid,unsigned speed,uint32_t at){
 if(!r->enabled)return;
 if(!valid||speed>255){raceInvalidate(r,1);return;}
 unsigned had=r->valid,prev=r->lastSpeed;uint32_t before=r->lastAt,dt=at-before;
 if(had&&dt==0)return;
 if(had&&dt>=0x80000000U)return; // evento atrasado, nao retrocede o relogio.
 if(had&&dt>RACE_GAP_MS){raceInvalidate(r,1);had=0;}
 if(had){
  unsigned diff=speed>prev?speed-prev:prev-speed;
  if((uint64_t)diff*1000>(uint64_t)120*dt){raceInvalidate(r,3);return;} // salto incompativel.
 }
 r->valid=1;r->lastAt=at;r->lastSpeed=speed;
 if(speed==0&&(!had||prev==0)){
  if(!had||prev!=0){r->zeroAt=at;r->zeroCount=1;}else if(r->zeroCount<2)++r->zeroCount;
  r->ready=r->zeroCount>=2&&(uint32_t)(at-r->zeroAt)>=300;
  r->running=r->rolling=0;r->gForce=0;if(r->ready)r->reason=0;return;
 }
 int launch=had&&r->ready&&prev==0;
 r->ready=0;r->zeroCount=0;
 if(launch){
  r->launchAt=before+dt/2;r->running=1;r->rolling=0;r->reason=0;r->distance=0;
  memset(r->lastSplit,0,sizeof(r->lastSplit));
 }
 if(!had)return;
 r->gForce=((double)speed-prev)*1000.0/(3.6*9.80665*dt);
 if(r->running){
  if((uint32_t)(at-r->launchAt)>RACE_MAX_MS){r->running=0;r->reason=2;}
  else{
   if(prev<60&&speed>=60&&!r->lastSplit[RACE_060])raceRecord(r,RACE_060,raceCross(before,prev,dt,speed,60)-r->launchAt,0);
   if(prev<100&&speed>=100&&!r->lastSplit[RACE_0100])raceRecord(r,RACE_0100,raceCross(before,prev,dt,speed,100)-r->launchAt,0);
   double old=r->distance;
   double increment=launch?(double)speed*(at-r->launchAt)/7200.0:((double)prev+speed)*dt/7200.0;
   r->distance+=increment;
   const double targets[2]={201.168,402.336};
   for(unsigned i=0;i<2;++i){
    unsigned metric=RACE_EIGHTH+i;
    if(!r->lastSplit[metric]&&old<targets[i]&&r->distance>=targets[i]){
     double fraction=(targets[i]-old)/increment;
     uint32_t crossing=launch?r->launchAt+(uint32_t)((at-r->launchAt)*fraction):before+(uint32_t)(dt*fraction);
     unsigned trap=(unsigned)(((double)prev+((double)speed-prev)*fraction)*10+0.5);
     raceRecord(r,metric,crossing-r->launchAt,trap);
    }
   }
  }
 }
 if(prev<100&&speed>=100){r->rollingAt=raceCross(before,prev,dt,speed,100);r->rolling=1;}
 if(r->rolling&&speed<100)r->rolling=0;
 if(r->rolling&&prev<200&&speed>=200){
  raceRecord(r,RACE_100200,raceCross(before,prev,dt,speed,200)-r->rollingAt,0);r->rolling=0;
 }
 if(speed==0){r->zeroAt=at;r->zeroCount=1;r->ready=r->running=r->rolling=0;r->gForce=0;}
 if(r->lastSplit[RACE_QUARTER]&&r->lastSplit[RACE_100200])r->running=0;
}
