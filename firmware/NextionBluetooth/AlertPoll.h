#pragma once
#include "PollPlan.h"
// Acrescenta no máximo um sensor de alerta ao lote CAN. No modo individual,
// reserva no máximo uma consulta em dez, mantendo as demais para o Racing.
static uint32_t alertPollMask(uint32_t watch){watch&=ALL_SIGNAL_MASK;if(watch&(1UL<<15))watch|=(1UL<<7)|(1UL<<28);return watch&~(1UL<<15);}
static unsigned alertRacingPoll(PollPlan *p,uint32_t watch,uint32_t available,uint32_t now,unsigned seq,int batch,unsigned ids[POLL_BATCH_MAX],unsigned count){
 uint32_t mask=alertPollMask(watch)&available;
 if(!batch&&seq%10!=9)return count;
 for(unsigned k=0;k<SIGNAL_COUNT;++k){
  unsigned id=(p->coldCursor+k)%SIGNAL_COUNT;if(!(mask&(1UL<<id)))continue;
  int duplicate=0;for(unsigned j=0;j<count;++j)if(ids[j]==id)duplicate=1;if(duplicate)continue;
  uint32_t period=id==28?30000U:(POLL_TEMPERATURE_MASK&(1UL<<id))?2000U:1000U;
  if((p->seen&(1UL<<id))&&now-p->last[id]<period)continue;
  if(batch&&count<POLL_BATCH_MAX)ids[count++]=id;
  else if(!batch){ids[0]=id;count=1;}
  p->coldCursor=(id+1)%SIGNAL_COUNT;return count;
 }return count;
}
