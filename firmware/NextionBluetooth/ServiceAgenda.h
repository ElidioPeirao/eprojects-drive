#pragma once
#include <stdint.h>
#include <string.h>
#include "PanelProfiles.h"
#include "FleetCalendar.h"
enum {SERVICE_MAX=8,SERVICE_OFF=0,SERVICE_PENDING=1,SERVICE_OK=2,SERVICE_SOON=3,SERVICE_DUE=4};
typedef struct {char name[17];uint32_t lastKm,intervalKm,lastDay;uint16_t intervalMonths;uint8_t hasKm,hasDate;} ServiceItem;
typedef struct {uint32_t magic,version,day,remindKm,remindDays;uint64_t odometerMm;uint8_t hasDate,hasOdometer;uint8_t reserved[6];ServiceItem items[SERVICE_MAX];uint32_t checksum;} AgendaStore;
typedef struct {uint32_t at;unsigned speed;uint32_t remainder;uint8_t previous,odometerConfirmed;} AgendaRuntime;
typedef struct {unsigned state;int64_t kmLeft;int32_t daysLeft;uint32_t nextDay;uint8_t kmKnown,dateKnown;} ServiceStatus;
static void agendaInit(AgendaStore *s){
 memset(s,0,sizeof(*s));s->magic=0x4147454e;s->version=1;s->remindKm=500;s->remindDays=30;
 static const char *names[]={"OLEO MOTOR","FILTRO OLEO","FILTRO AR","FILTRO COMBUST","VELAS","FLUIDO FREIO","CORREIA","PERSONALIZADO"};
 for(unsigned i=0;i<SERVICE_MAX;++i)strcpy(s->items[i].name,names[i]);
}
static int serviceItemValid(const ServiceItem *i){
 if(i->name[16]||!i->name[0]||i->lastKm>9999999||i->intervalKm>1000000||i->lastDay>=36525||i->intervalMonths>120||i->hasKm>1||i->hasDate>1)return 0;
 for(unsigned n=0;i->name[n];++n)if((unsigned char)i->name[n]<32||(unsigned char)i->name[n]>126)return 0;
 uint32_t next;if(i->hasDate&&i->intervalMonths&&!fleetAddMonths(i->lastDay,i->intervalMonths,&next))return 0;return 1;
}
static void agendaSeal(AgendaStore *s){s->checksum=driveHash(s,(unsigned)((uint8_t*)&s->checksum-(uint8_t*)s));}
static int agendaValid(const AgendaStore *s){
 if(s->magic!=0x4147454e||s->version!=1||s->day>=36525||s->remindKm>100000||s->remindDays>365||s->odometerMm>9999999000000ULL||s->hasDate>1||s->hasOdometer>1||s->checksum!=driveHash(s,(unsigned)((const uint8_t*)&s->checksum-(const uint8_t*)s)))return 0;
 for(unsigned i=0;i<SERVICE_MAX;++i)if(!serviceItemValid(&s->items[i]))return 0;return 1;
}
static void agendaSpeed(AgendaStore *s,AgendaRuntime *r,unsigned speed,uint32_t at,int valid){
 if(!valid||speed>255){r->previous=0;return;}
 if(r->previous){uint32_t dt=at-r->at;if((int32_t)dt<=0)return;if(dt<=2500&&s->hasOdometer){
  uint64_t d=(uint64_t)(speed+r->speed)*dt*1000+r->remainder;
  uint64_t next=s->odometerMm+d/7200;s->odometerMm=next>9999999000000ULL?9999999000000ULL:next;r->remainder=d%7200;
 }}
 r->previous=1;r->at=at;r->speed=speed;
}
static ServiceStatus serviceStatus(const ServiceItem *i,const AgendaStore *s,const AgendaRuntime *r,const FleetClock *clock){
 ServiceStatus out;memset(&out,0,sizeof(out));if(!i->intervalKm&&!i->intervalMonths)return out;
 out.state=SERVICE_OK;
 if(i->intervalKm){
  if(i->hasKm&&s->hasOdometer&&r->odometerConfirmed){out.kmKnown=1;out.kmLeft=(int64_t)i->lastKm+i->intervalKm-(int64_t)(s->odometerMm/1000000);
   if(out.kmLeft<=0)out.state=SERVICE_DUE;else if(out.kmLeft<=s->remindKm)out.state=SERVICE_SOON;
  }else out.state=SERVICE_PENDING;
 }
 if(i->intervalMonths){
  if(i->hasDate&&clock->confirmed&&fleetAddMonths(i->lastDay,i->intervalMonths,&out.nextDay)){
   out.dateKnown=1;out.daysLeft=(int32_t)out.nextDay-(int32_t)clock->day;
   if(out.daysLeft<=0)out.state=SERVICE_DUE;
   else if(out.daysLeft<=(int32_t)s->remindDays&&out.state<SERVICE_SOON)out.state=SERVICE_SOON;
  }else if(out.state<SERVICE_SOON)out.state=SERVICE_PENDING;
 }
 return out;
}
static int serviceRecord(ServiceItem *i,const AgendaStore *s,const AgendaRuntime *r,const FleetClock *clock){
 if((i->intervalKm&&(!r->odometerConfirmed||!s->hasOdometer))||(i->intervalMonths&&!clock->confirmed))return 0;
 if(!r->odometerConfirmed&&!clock->confirmed)return 0;
 i->hasKm=r->odometerConfirmed&&s->hasOdometer;i->hasDate=clock->confirmed;
 if(i->hasKm)i->lastKm=s->odometerMm/1000000;
 if(i->hasDate)i->lastDay=clock->day;return 1;
}
