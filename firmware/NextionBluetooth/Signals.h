#pragma once
#include <stdint.h>
#include <stdio.h>
#include "ObdParser.h"
enum { SIGNAL_COUNT=31 };
#define DEFAULT_SIGNAL_MASK 3UL
#define ALL_SIGNAL_MASK ((1UL<<SIGNAL_COUNT)-1)
typedef struct {const char *label,*unit;uint8_t pid,bytes,decimals;int32_t mul,div,offset;} SignalDef;
static const SignalDef SIGNALS[SIGNAL_COUNT]={
 {"ROTACAO","rpm",0x0C,2,0,1,4,0},
 {"VELOCIDADE","km/h",0x0D,1,0,1,1,0},
 {"TEMP. MOTOR","C",0x05,1,0,1,1,-40},
 {"TEMP. OLEO","C",0x5C,1,0,1,1,-40},
 {"TEMP. ADM.","C",0x0F,1,0,1,1,-40},
 {"BORBOLETA","%",0x11,1,1,1000,255,0},
 {"CARGA MOTOR","%",0x04,1,1,1000,255,0},
 {"MAP ABSOLUTO","bar abs",0x0B,1,2,1,1,0},
 {"TENSAO ECU","V",0x42,2,2,1,10,0},
 {"FLUXO MAF","g/s",0x10,2,2,1,1,0},
 {"AVANCO IGN.","graus",0x0E,1,1,5,1,-640},
 {"COMBUSTIVEL","%",0x2F,1,1,1000,255,0},
 {"TEMPO MOTOR","s",0x1F,2,0,1,1,0},
 {"PRESS. COMB.","bar",0x0A,1,2,3,1,0},
 {"TEMP. EXTERNA","C",0x46,1,0,1,1,-40},
 {"TURBO RELATIVO","bar",0x0B,1,2,1,1,0},
 {"PRESS. RAIL","bar",0x23,2,1,1,1,0},
 {"STFT B1","%",0x06,1,1,1000,128,-1000},
 {"LTFT B1","%",0x07,1,1,1000,128,-1000},
 {"BORBOLETA B","%",0x47,1,1,1000,255,0},
 {"PEDAL D","%",0x49,1,1,1000,255,0},
 {"PEDAL E","%",0x4A,1,1,1000,255,0},
 {"EGR COMAND.","%",0x2C,1,1,1000,255,0},
 {"ERRO EGR","%",0x2D,1,1,1000,128,-1000},
 {"PURGA EVAP","%",0x2E,1,1,1000,255,0},
 {"CATALIS. B1","C",0x3C,2,1,1,1,-400},
 {"CATALIS. B2","C",0x3D,2,1,1,1,-400},
 {"CONSUMO HOR.","L/h",0x5E,2,2,5,1,0},
 {"PRESS. ATM.","bar abs",0x33,1,2,1,1,0},
 {"DIST. MIL","km",0x21,2,0,1,1,0},
 // No universal Mode 01 PID: enable only after an OEM implementation is identified.
 {"PRESS. OLEO","bar",0,0,2,1,1,0},

};
static unsigned signalCount(uint32_t mask){unsigned n=0;for(unsigned i=0;i<SIGNAL_COUNT;++i)if(mask&(1UL<<i))++n;return n;}
static int signalDecode(const char *reply,unsigned index,int32_t *value){
 if(index>=SIGNAL_COUNT||index==15||!SIGNALS[index].bytes)return 0;
 uint32_t raw=0;const SignalDef *s=&SIGNALS[index];
 if(!obdParsePid(reply,s->pid,s->bytes,&raw))return 0;
 *value=(int32_t)(((int64_t)raw*s->mul)/s->div+s->offset);return 1;
}
static void signalFormat(unsigned index,int32_t value,char *out,unsigned size){
 if(index>=SIGNAL_COUNT){snprintf(out,size,"---");return;}
 unsigned decimals=SIGNALS[index].decimals;
 int64_t magnitude=value;int negative=magnitude<0;if(negative)magnitude=-magnitude;
 if(!decimals)snprintf(out,size,"%ld",(long)value);
 else{
  unsigned base=decimals==1?10:100;
  snprintf(out,size,"%s%lu.%0*lu",negative?"-":"",(unsigned long)(magnitude/base),(int)decimals,(unsigned long)(magnitude%base));
 }
}
static uint32_t signalCapabilities(const uint32_t maps[3],uint8_t blocks){
 uint32_t result=0;
 for(unsigned i=0;i<SIGNAL_COUNT;++i){
  if(!SIGNALS[i].bytes)continue;
  if(i==15&&(!(blocks&2)||!(maps[1]&(1UL<<13))))continue;
  unsigned block=SIGNALS[i].pid/32,bit=32-(SIGNALS[i].pid%32);
  if(block<3&&(blocks&(1U<<block))&&(maps[block]&(1UL<<bit)))result|=1UL<<i;
 }
 return result;
}
static uint32_t signalKnown(uint8_t blocks){
 uint32_t result=1UL<<30;for(unsigned i=0;i<SIGNAL_COUNT;++i)if(SIGNALS[i].bytes&&(i!=15||(blocks&2))&&(blocks&(1U<<(SIGNALS[i].pid/32))))result|=1UL<<i;
 return result;
}

static int signalNext(uint32_t mask,unsigned start){
 for(unsigned n=0;n<SIGNAL_COUNT;++n){unsigned i=(start+n)%SIGNAL_COUNT;if(mask&(1UL<<i))return (int)i;}
 return -1;
}
