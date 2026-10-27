#pragma once
#include "Signals.h"
#include <string.h>
typedef struct {uint32_t at[SIGNAL_COUNT];uint8_t failures[SIGNAL_COUNT];} SensorBackoff;
static uint32_t sensorRetryMs(unsigned failures){return !failures?0:failures==1?2000:failures==2?5000:15000;}
static uint32_t sensorReadyMask(const SensorBackoff *s,uint32_t now){uint32_t mask=0;for(unsigned i=0;i<SIGNAL_COUNT;++i)if(!s->failures[i]||(uint32_t)(now-s->at[i])>=sensorRetryMs(s->failures[i]))mask|=1UL<<i;return mask;}
static void sensorObserve(SensorBackoff *s,unsigned i,int valid,uint32_t now){if(i>=SIGNAL_COUNT)return;s->at[i]=now;if(valid)s->failures[i]=0;else if(s->failures[i]<3)++s->failures[i];}
