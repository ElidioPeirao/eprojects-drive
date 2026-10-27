#pragma once
#include "Signals.h"
#include "DtcParser.h"

enum {FF_FIELD_COUNT=15,FF_ROWS=5};
enum FreezeState {FF_UNREAD,FF_READING,FF_OK,FF_PARTIAL,FF_EMPTY,FF_OTHER_DTC,FF_AMBIGUOUS,FF_UNSUPPORTED,FF_ERROR,FF_CANCELLED,FF_CHANGED};
static const unsigned FF_SIGNALS[FF_FIELD_COUNT]={0,1,2,6,5,7,9,13,16,8,4,17,18,28,3};
typedef struct {uint32_t ecu,raw;} FreezeRecord;
typedef struct {FreezeRecord rows[DTC_ECUS];unsigned count;uint8_t malformed,negative,unsupported,noData;} FreezeReply;
typedef struct {uint32_t request,ecu,valid;uint16_t dtc;uint8_t state,simulated;int32_t values[FF_FIELD_COUNT];uint32_t mileage10;uint8_t hasMileage;} FreezeSnapshot;

// All fields fit one CAN ISO-TP single frame: 42 PID frame data[1..4].
// headers=3/8: CAN 11/29 bits; headers=6: legacy header plus trailing checksum.
// No search through arbitrary bytes, no live Mode 01 fallback, no merging ECUs.
static void freezeParse(const char *reply,unsigned headers,unsigned pid,unsigned frame,unsigned bytes,int filter,uint32_t target,FreezeReply *out){
 memset(out,0,sizeof(*out));if(!reply||bytes<1||bytes>4||(headers!=3&&headers!=8&&headers!=6)){out->malformed=1;return;}
 const char *p=reply;
 while(*p){
  char line[128];unsigned n=0;int valid=1;
  while(*p=='\r'||*p=='\n'||*p=='>')++p;
  while(*p&&*p!='\r'&&*p!='\n'&&*p!='>'){char c=(char)toupper((unsigned char)*p++);if(isspace((unsigned char)c))continue;if(n<sizeof(line)-1)line[n++]=c;else valid=0;}line[n]=0;
  if(!n)continue;
  if(!strcmp(line,"NODATA")){out->noData=1;continue;}
  if(!strcmp(line,"?")){out->unsupported=1;continue;}
  if(strstr(line,"ERROR")||!strcmp(line,"STOPPED")||strstr(line,"BUFFERFULL")||!strcmp(line,"UNABLETOCONNECT")){out->malformed=1;continue;}
  for(unsigned i=0;i<n;++i)if(dtcHex(line[i])<0)valid=0;
  if(!valid)continue; // echo with non-hex characters / SEARCHING / status text
  if(n<=headers||(n-headers)%2)continue;
  uint32_t ecu=0;for(unsigned i=0;i<headers;++i)ecu=(ecu<<4)|dtcHex(line[i]);
  if(filter&&ecu!=target)continue;
  uint8_t data[60];unsigned used=(n-headers)/2;if(used>sizeof(data)){out->malformed=1;continue;}
  for(unsigned i=0;i<used;++i)data[i]=(dtcHex(line[headers+2*i])<<4)|dtcHex(line[headers+2*i+1]);
  unsigned begin=0,length=used;
  if(headers==3||headers==8){
   if(!used||used>8||data[0]>>4||!(data[0]&15)||(data[0]&15)>used-1){out->malformed=1;continue;}
   begin=1;length=data[0]&15;
  }else{if(!used){out->malformed=1;continue;}--length;} // legacy checksum is not payload
  const uint8_t *payload=data+begin;
  if(length>=3&&payload[0]==0x7f&&payload[1]==2){out->negative=1;if(payload[2]==0x11||payload[2]==0x12||payload[2]==0x31)out->unsupported=1;continue;}
  if(length<3||payload[0]!=0x42||payload[1]!=pid||payload[2]!=frame)continue;
  if(length!=3+bytes){out->malformed=1;continue;}
  uint32_t raw=0;for(unsigned i=0;i<bytes;++i)raw=(raw<<8)|payload[3+i];
  int duplicate=0;for(unsigned i=0;i<out->count;++i)if(out->rows[i].ecu==ecu){duplicate=1;if(out->rows[i].raw!=raw)out->malformed=1;}
  if(duplicate)continue;
  if(out->count==DTC_ECUS){out->malformed=1;continue;}
  out->rows[out->count].ecu=ecu;out->rows[out->count++].raw=raw;
 }
}
static unsigned freezeOwner(const FreezeReply *r,uint16_t code,uint32_t *ecu,uint16_t *other){
 if(r->malformed)return FF_ERROR;
 unsigned matches=0;for(unsigned i=0;i<r->count;++i)if(r->rows[i].raw==code&&code){++matches;*ecu=r->rows[i].ecu;}
 if(matches>1)return FF_AMBIGUOUS;
 if(matches==1)return FF_OK;
 for(unsigned i=0;i<r->count;++i)if(r->rows[i].raw){*other=(uint16_t)r->rows[i].raw;return FF_OTHER_DTC;}
 return r->unsupported?FF_UNSUPPORTED:r->negative?FF_ERROR:FF_EMPTY;
}
static int freezeRaw(const FreezeReply *r,uint32_t *raw){if(r->malformed||r->negative||r->count!=1)return 0;*raw=r->rows[0].raw;return 1;}
static int32_t freezeValue(unsigned field,uint32_t raw){const SignalDef *s=&SIGNALS[FF_SIGNALS[field]];return (int32_t)(((int64_t)raw*s->mul)/s->div+s->offset);}
static void freezeReset(FreezeSnapshot *s,uint32_t request,uint16_t code,uint32_t ecu,int simulated){memset(s,0,sizeof(*s));s->request=request;s->dtc=code;s->ecu=ecu;s->state=FF_UNREAD;s->simulated=!!simulated;}
