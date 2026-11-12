#pragma once
#include "FleetCalendar.h"
#include <string.h>
#include <stdio.h>
enum {OBSERVED_MAX=192};
typedef struct {uint16_t code;char ecu[12];uint32_t day;uint8_t dated;} ObservedFault;
typedef struct {ObservedFault rows[OBSERVED_MAX];unsigned count;} ObservedFaults;
static const ObservedFault *observedFind(const ObservedFaults *s,uint16_t code,const char *ecu){for(unsigned i=0;i<s->count;++i)if(s->rows[i].code==code&&!strcmp(s->rows[i].ecu,ecu))return &s->rows[i];return 0;}
static void observedRecord(ObservedFaults *s,uint16_t code,const char *ecu,int clockConfirmed,uint32_t day){
 if(!code||!ecu||strlen(ecu)>=12)return;
 ObservedFault *row=0;for(unsigned i=0;i<s->count;++i)if(s->rows[i].code==code&&!strcmp(s->rows[i].ecu,ecu)){row=&s->rows[i];break;}
 if(!row){if(s->count==OBSERVED_MAX)return;row=&s->rows[s->count++];memset(row,0,sizeof(*row));row->code=code;snprintf(row->ecu,sizeof(row->ecu),"%s",ecu);}
 if(!row->dated&&clockConfirmed&&day<36525){row->day=day;row->dated=1;}
}
