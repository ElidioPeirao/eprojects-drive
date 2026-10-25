#pragma once
#include <stdint.h>
#include <string.h>
#include "Signals.h"
#include "PanelProfiles.h"

enum {ALERT_COUNT=8,ALERT_HISTORY_MAX=24};
typedef struct {const char *name;int8_t signal;uint8_t low;int32_t min,max,step,initial,hysteresis;uint16_t confirmMs;uint32_t freshMs;} AlertDef;
static const AlertDef ALERT_DEFS[ALERT_COUNT]={
 {"TEMP MOTOR",2,0,-40,215,1,105,3,1500,10000},
 {"TEMP OLEO",3,0,-40,215,1,125,3,1500,10000},
 {"TURBO",15,0,-100,500,5,150,10,400,5000},
 {"TENSAO BAIXA",8,1,100,6000,10,1150,30,1500,7000},
 {"TENSAO ALTA",8,0,100,6000,10,1500,30,1500,7000},
 {"ROTACAO",0,0,500,16000,100,6000,200,250,5000},
 {"VELOCIDADE",1,0,1,255,1,120,3,750,5000},
 {"SEM DADOS",-1,0,2,60,1,5,1,400,0}
};
typedef struct {int32_t limit;uint8_t enabled,severity;uint8_t reserved[2];} AlertRule;
typedef struct {uint32_t id,session,at,duration;int32_t peak,limit;uint8_t rule,severity,active,ack,uncertain,reason;uint8_t reserved[2];} AlertRecord;
typedef struct {uint32_t magic,version,nextId,count;AlertRecord rows[ALERT_HISTORY_MAX];uint32_t checksum;} AlertHistory;
typedef struct {uint32_t began,lastSample,recordId;int32_t peak;uint8_t active,pending,ack,uncertain;} AlertState;
typedef struct {AlertState states[ALERT_COUNT];uint32_t revision;} AlertRuntime;
typedef struct {uint32_t now,session,lastDataAt,known,available,valid;int32_t values[SIGNAL_COUNT];uint32_t at[SIGNAL_COUNT];uint8_t expected,reading,connected;} AlertInput;
static void alertDefaults(AlertRule out[ALERT_COUNT]){memset(out,0,ALERT_COUNT*sizeof(*out));for(unsigned i=0;i<ALERT_COUNT;++i){out[i].limit=ALERT_DEFS[i].initial;out[i].severity=1;}}
static int alertRuleValid(unsigned i,const AlertRule *r){return i<ALERT_COUNT&&r->enabled<=1&&r->severity>=1&&r->severity<=2&&r->limit>=ALERT_DEFS[i].min&&r->limit<=ALERT_DEFS[i].max;}
static int alertRulesValid(const AlertRule r[ALERT_COUNT]){for(unsigned i=0;i<ALERT_COUNT;++i)if(!alertRuleValid(i,&r[i]))return 0;return !(r[3].enabled&&r[4].enabled&&r[3].limit>=r[4].limit);}
static uint32_t alertWatchMask(const AlertRule r[ALERT_COUNT]){uint32_t m=0;for(unsigned i=0;i<ALERT_COUNT;++i)if(r[i].enabled&&ALERT_DEFS[i].signal>=0)m|=1UL<<ALERT_DEFS[i].signal;return m;}
static void alertHistoryInit(AlertHistory *h){memset(h,0,sizeof(*h));h->magic=0x414c4853;h->version=1;h->nextId=1;}
static void alertHistorySeal(AlertHistory *h){h->checksum=driveHash(h,(unsigned)((uint8_t*)&h->checksum-(uint8_t*)h));}
static int alertHistoryValid(const AlertHistory *h){
 if(h->magic!=0x414c4853||h->version!=1||!h->nextId||h->count>ALERT_HISTORY_MAX||h->checksum!=driveHash(h,(unsigned)((const uint8_t*)&h->checksum-(const uint8_t*)h)))return 0;
 for(unsigned i=0;i<h->count;++i){const AlertRecord *r=&h->rows[i];if(!r->id||r->rule>=ALERT_COUNT||r->severity<1||r->severity>2||r->ack>1||r->active>1||r->uncertain>1||r->reason>4)return 0;for(unsigned j=0;j<i;++j)if(h->rows[j].id==r->id)return 0;}
 return 1;
}
static AlertRecord *alertRecord(AlertHistory *h,uint32_t id){if(!id)return 0;for(unsigned i=0;i<h->count;++i)if(h->rows[i].id==id)return &h->rows[i];return 0;}
static void alertFinish(AlertRuntime *e,AlertHistory *h,unsigned i,uint32_t now,unsigned reason){
 AlertState *s=&e->states[i];AlertRecord *r=alertRecord(h,s->recordId);
 if(r&&s->active){r->duration=now-r->at;r->active=0;r->reason=(uint8_t)reason;r->ack=s->ack;r->uncertain=s->uncertain;}
 if(s->active||s->pending)++e->revision;memset(s,0,sizeof(*s));
}
static void alertEndAll(AlertRuntime *e,AlertHistory *h,uint32_t now,unsigned reason){for(unsigned i=0;i<ALERT_COUNT;++i)alertFinish(e,h,i,now,reason);}
static void alertAcknowledge(AlertRuntime *e,AlertHistory *h,int rule){
 for(unsigned i=0;i<ALERT_COUNT;++i)if((rule<0||(int)i==rule)&&e->states[i].active&&!e->states[i].ack){e->states[i].ack=1;AlertRecord *r=alertRecord(h,e->states[i].recordId);if(r)r->ack=1;++e->revision;}
}
static unsigned alertActiveCount(const AlertRuntime *e){unsigned n=0;for(unsigned i=0;i<ALERT_COUNT;++i)n+=!!e->states[i].active;return n;}
static int alertPriority(const AlertRuntime *e,const AlertRule rules[ALERT_COUNT]){
 int best=-1;for(unsigned i=0;i<ALERT_COUNT;++i)if(e->states[i].active){if(best<0||rules[i].severity>rules[best].severity||(rules[i].severity==rules[best].severity&&e->states[best].ack&&!e->states[i].ack))best=(int)i;}return best;
}
static void alertEvaluate(AlertRuntime *e,AlertHistory *h,const AlertRule rules[ALERT_COUNT],const AlertInput *in){
 for(unsigned i=0;i<ALERT_COUNT;++i){
  const AlertDef *d=&ALERT_DEFS[i];const AlertRule *c=&rules[i];AlertState *s=&e->states[i];
  if(!c->enabled||!in->expected){alertFinish(e,h,i,in->now,2);continue;}
  int32_t value=0;uint32_t sample=in->now;int valid=1;
  if(d->signal<0)value=(int32_t)((in->now-in->lastDataAt)/1000U);
  else{unsigned k=(unsigned)d->signal;sample=in->at[k];value=in->values[k];valid=in->connected&&in->reading&&(in->known&(1UL<<k))&&(in->available&(1UL<<k))&&(in->valid&(1UL<<k))&&in->now-sample<=d->freshMs;}
  if(!valid){s->pending=0;if(s->active&&!s->uncertain){s->uncertain=1;++e->revision;}AlertRecord *r=alertRecord(h,s->recordId);if(r&&s->active){r->uncertain=1;r->duration=in->now-r->at;}continue;}
  if(s->uncertain){s->uncertain=0;++e->revision;}
  int bad=d->low?value<c->limit:value>c->limit;
  int safe=d->low?value>=c->limit+d->hysteresis:value<=c->limit-d->hysteresis;
  if(s->active){
   if(safe){alertFinish(e,h,i,in->now,0);continue;}
   if(d->low?value<s->peak:value>s->peak)s->peak=value;
   AlertRecord *r=alertRecord(h,s->recordId);if(r){r->peak=s->peak;r->duration=in->now-r->at;r->uncertain=0;r->ack=s->ack;}
   continue;
  }
  if(!bad){s->pending=0;continue;}
  if(!s->pending){s->pending=1;s->began=sample;s->lastSample=sample;s->peak=value;continue;}
  if(d->low?value<s->peak:value>s->peak)s->peak=value;
  // Somente uma amostra nova pode confirmar um limite de sensor; atraso da UI não conta como medição.
  if(sample==s->lastSample||sample-s->began<d->confirmMs)continue;
  s->lastSample=sample;s->active=1;s->pending=0;s->ack=s->uncertain=0;
  if(h->count==ALERT_HISTORY_MAX){
   unsigned drop=h->count-1;while(drop&&h->rows[drop].active)--drop;
   memmove(h->rows+drop,h->rows+drop+1,(h->count-drop-1)*sizeof(h->rows[0]));--h->count;
  }
  ++h->count;
  memmove(h->rows+1,h->rows,(h->count-1)*sizeof(h->rows[0]));memset(&h->rows[0],0,sizeof(h->rows[0]));
  AlertRecord *r=&h->rows[0];while(alertRecord(h,h->nextId)){if(!++h->nextId)h->nextId=1;}r->id=h->nextId++;if(!h->nextId)h->nextId=1;r->session=in->session;r->at=in->now;r->peak=s->peak;r->limit=c->limit;r->rule=i;r->severity=c->severity;r->active=1;s->recordId=r->id;++e->revision;
 }
}
