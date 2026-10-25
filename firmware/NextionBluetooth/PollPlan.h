#pragma once
#include "Signals.h"
#include <string.h>
#include <ctype.h>
enum {POLL_BATCH_MAX=6};
#define POLL_TEMPERATURE_MASK ((1UL<<2)|(1UL<<3)|(1UL<<4)|(1UL<<14)|(1UL<<25)|(1UL<<26)|(1UL<<28))
typedef struct {uint32_t last[SIGNAL_COUNT],seen;unsigned hotCursor,coldCursor,hotSinceCold;} PollPlan;
static void pollReset(PollPlan *p){memset(p,0,sizeof(*p));}
static int pollColdDue(const PollPlan *p,unsigned i,uint32_t now){return !(p->seen&(1UL<<i))||(uint32_t)(now-p->last[i])>=(i==28?30000U:2000U);}
static unsigned pollChoose(PollPlan *p,uint32_t mask,uint32_t now,unsigned limit,unsigned out[POLL_BATCH_MAX]){
 if(limit>POLL_BATCH_MAX)limit=POLL_BATCH_MAX;
 if(!limit)return 0;
 mask&=ALL_SIGNAL_MASK;uint32_t hot=mask&~POLL_TEMPERATURE_MASK,cold=mask&POLL_TEMPERATURE_MASK;
 int coldIndex=-1;
 for(unsigned k=0;k<SIGNAL_COUNT;++k){unsigned i=(p->coldCursor+k)%SIGNAL_COUNT;if((cold&(1UL<<i))&&pollColdDue(p,i,now)){coldIndex=i;break;}}
 unsigned count=0;
 // Temperaturas recebem uma vaga limitada; nao atrasam uma rodada inteira de dados rapidos.
 if(coldIndex>=0&&(!hot||p->hotSinceCold>=6)){
  out[count++]=(unsigned)coldIndex;p->coldCursor=(coldIndex+1)%SIGNAL_COUNT;p->hotSinceCold=0;
 }
 for(unsigned k=0,start=p->hotCursor;k<SIGNAL_COUNT&&count<limit;++k){
  unsigned i=(start+k)%SIGNAL_COUNT;if(hot&(1UL<<i)){out[count++]=i;p->hotCursor=(i+1)%SIGNAL_COUNT;}
 }
 // Se o lote tem vagas, inclua temperaturas vencidas sem retirar uma consulta rapida.
 for(unsigned k=0;k<SIGNAL_COUNT&&count<limit;++k){
  unsigned i=(p->coldCursor+k)%SIGNAL_COUNT;if(!(cold&(1UL<<i))||!pollColdDue(p,i,now))continue;
  int duplicate=0;for(unsigned n=0;n<count;++n)if(out[n]==i)duplicate=1;
  if(!duplicate)out[count++]=i;
 }
 return count;
}
static void pollMark(PollPlan *p,unsigned index,uint32_t now){
 p->last[index]=now;p->seen|=1UL<<index;
 if(!(POLL_TEMPERATURE_MASK&(1UL<<index))){if(p->hotSinceCold<6)++p->hotSinceCold;}
 else{p->coldCursor=(index+1)%SIGNAL_COUNT;p->hotSinceCold=0;}
}
// Decodifica UMA resposta completa, sem juntar PIDs de ECUs diferentes.
static int pollPayload(const uint8_t *data,unsigned size,const unsigned ids[],unsigned count,int32_t values[]){
 if(!size||data[0]!=0x41||!count||count>POLL_BATCH_MAX)return 0;
 uint32_t seen=0;int32_t temp[POLL_BATCH_MAX]={0};unsigned pos=1;
 while(pos<size){
  unsigned pid=data[pos++],slot=count;
  for(unsigned i=0;i<count;++i)if(ids[i]<SIGNAL_COUNT&&SIGNALS[ids[i]].pid==pid){slot=i;break;}
  if(slot==count||(seen&(1UL<<slot)))return 0;
  const SignalDef *s=&SIGNALS[ids[slot]];if(pos+s->bytes>size)return 0;
  uint32_t raw=0;for(unsigned b=0;b<s->bytes;++b)raw=(raw<<8)|data[pos++];
  temp[slot]=(int32_t)(((int64_t)raw*s->mul)/s->div+s->offset);seen|=1UL<<slot;
 }
 if(seen!=((1UL<<count)-1))return 0;
 memcpy(values,temp,count*sizeof(*values));return 1;
}
// ATH0/ATS0/CAF1: aceita linha simples e multiquadros numerados pelo ELM.
// Dois quadros "0:" intercalados sao ambiguos sem cabecalhos: rejeita e usa consultas individuais.
static int pollDecodeBatch(const char *reply,const unsigned ids[],unsigned count,int32_t values[]){
 if(!reply||!ids||!values||!count||count>POLL_BATCH_MAX)return 0;
 for(unsigned i=0;i<count;++i){if(ids[i]>=SIGNAL_COUNT)return 0;for(unsigned j=0;j<i;++j)if(ids[i]==ids[j])return 0;}
 const char *p=reply;uint8_t packet[64]={0};unsigned declared=0,used=0,next=0;
 int active=0,found=0;int32_t result[POLL_BATCH_MAX]={0};
 while(*p){
  char line[164];unsigned n=0;int valid=1;
  while(*p=='\r'||*p=='\n'||*p=='>')++p;
  while(*p&&*p!='\r'&&*p!='\n'&&*p!='>'){
   char c=(char)toupper((unsigned char)*p++);if(isspace((unsigned char)c))continue;
   if(n<sizeof(line)-1)line[n++]=c;else valid=0;
  }
  line[n]=0;if(!n)continue;
  if(!strcmp(line,"NODATA")||!strcmp(line,"?")||strstr(line,"ERROR")||strstr(line,"STOPPED"))return 0;
  if(n==3&&obdHex(line[0])>=0&&obdHex(line[1])>=0&&obdHex(line[2])>=0){
   if(active||declared)return 0;
   declared=(obdHex(line[0])<<8)|(obdHex(line[1])<<4)|obdHex(line[2]);
   if(!declared||declared>sizeof(packet))return 0;
   continue;
  }
  unsigned offset=0;
  if(n>2&&line[1]==':'){
   int frame=obdHex(line[0]);if(frame<0||!declared)return 0;
   if(!active){if(frame!=0)return 0;active=1;used=0;next=0;}
   if((unsigned)frame!=next)return 0;
   next=(next+1)&15;offset=2;
  }else if(active||declared)return 0;
  if((n-offset)%2)continue;
  for(unsigned i=offset;i<n;++i)if(obdHex(line[i])<0)valid=0;
  if(!valid)continue; // eco e SEARCHING nao sao dados.
  uint8_t bytes[80];unsigned length=(n-offset)/2;if(length>sizeof(bytes))return 0;
  for(unsigned i=0;i<length;++i)bytes[i]=(obdHex(line[offset+2*i])<<4)|obdHex(line[offset+2*i+1]);
  if(active){
   unsigned take=declared-used;if(take>length)take=length;
   memcpy(packet+used,bytes,take);used+=take;
   if(used==declared){
    int32_t candidate[POLL_BATCH_MAX]={0};
    if(pollPayload(packet,used,ids,count,candidate)&&!found){memcpy(result,candidate,count*sizeof(*result));found=1;}
    active=0;declared=used=0;
   }
  }else{
   int32_t candidate[POLL_BATCH_MAX]={0};
   if(pollPayload(bytes,length,ids,count,candidate)&&!found){memcpy(result,candidate,count*sizeof(*result));found=1;}
  }
 }
 if(active||declared||!found)return 0;
 memcpy(values,result,count*sizeof(*values));return 1;
}
