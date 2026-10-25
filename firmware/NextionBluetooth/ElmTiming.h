#pragma once
#include <stdint.h>
#include "PollPlan.h"
typedef struct {unsigned expected,stable;uint8_t disabled;} ElmResponsePlan;
// Aceleracao apenas para respostas CAN simples completas; conta TODAS as respostas observadas.
static unsigned elmCompleteResponses(const char *reply,const unsigned *ids,unsigned count){
 if(!reply||!count)return 0;
 unsigned total=0;const char *p=reply;
 while(*p){
  uint8_t bytes[16];unsigned used=0;int high=-1,valid=1;
  while(*p=='\r'||*p=='\n'||*p=='>')++p;
  while(*p&&*p!='\r'&&*p!='\n'&&*p!='>'){
   unsigned char c=*p++;if(c==' '||c=='\t')continue;int h=obdHex(c);
   if(h<0){valid=0;continue;}if(high<0)high=h;else{if(used<sizeof(bytes))bytes[used++]=(high<<4)|h;else valid=0;high=-1;}
  }
  if(!used)continue;
  int32_t values[POLL_BATCH_MAX]={};
  if(!valid||high>=0||!pollPayload(bytes,used,ids,count,values))return 0;
  if(++total>15)return 0;
 }
 return total;
}
static void elmObserve(ElmResponsePlan *p,unsigned count){
 if(!count){p->expected=p->stable=0;return;}
 if(p->expected==count){if(p->stable<3)++p->stable;}else{p->expected=count;p->stable=1;}
}
static unsigned elmExpected(const ElmResponsePlan *p){return !p->disabled&&p->stable>=3?p->expected:0;}
