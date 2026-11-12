#pragma once
#include "DtcParser.h"
enum {KM_MAX_ROWS=32,KM_PAGE_ROWS=4};
enum KilometerKind {KM_OBD_TOTAL,KM_UDS_TOTAL,KM_SINCE_CLEAR,KM_WITH_MIL};
enum KilometerState {KM_UNREAD,KM_READING,KM_OK,KM_PARTIAL,KM_EMPTY,KM_ERROR,KM_CANCELLED};
typedef struct {uint32_t ecu,raw;} KilometerValue;
typedef struct {KilometerValue rows[DTC_ECUS];unsigned count;uint8_t malformed,negative,noData;} KilometerReply;
typedef struct {uint32_t ecu,raw;uint8_t kind;} KilometerRow;
static int kilometerTotal(unsigned kind){return kind==KM_OBD_TOTAL||kind==KM_UDS_TOTAL;}
static void kilometerFormat(unsigned kind,uint32_t raw,char *out,unsigned size){if(kilometerTotal(kind))snprintf(out,size,"%lu,%lu km",(unsigned long)(raw/10),(unsigned long)(raw%10));else snprintf(out,size,"%lu km",(unsigned long)raw);}
static void kilometerParse(const char *reply,unsigned headers,const uint8_t *prefix,unsigned prefixSize,unsigned dataSize,KilometerReply *out){
 memset(out,0,sizeof(*out));if(!reply||(headers!=3&&headers!=8&&headers!=6)||!prefix||prefixSize<2||prefixSize>3||!dataSize||dataSize>4){out->malformed=1;return;}
 const char *p=reply;
 while(*p){
  char line[128];unsigned n=0;int valid=1;while(*p=='\r'||*p=='\n'||*p=='>')++p;
  while(*p&&*p!='\r'&&*p!='\n'&&*p!='>'){char c=toupper((unsigned char)*p++);if(isspace((unsigned char)c))continue;if(n<sizeof(line)-1)line[n++]=c;else valid=0;}line[n]=0;
  if(!n)continue;
  if(!strcmp(line,"NODATA")||!strcmp(line,"?")){out->noData=1;continue;}
  if(strstr(line,"ERROR")||!strcmp(line,"STOPPED")||strstr(line,"BUFFERFULL")||!strcmp(line,"UNABLETOCONNECT")){out->malformed=1;continue;}
  for(unsigned i=0;i<n;++i)if(dtcHex(line[i])<0)valid=0;
  if(!valid||n<=headers||(n-headers)%2)continue;
  uint32_t ecu=0;for(unsigned i=0;i<headers;++i)ecu=(ecu<<4)|dtcHex(line[i]);
  uint8_t bytes[60];unsigned count=(n-headers)/2;if(count>sizeof(bytes)){out->malformed=1;continue;}
  for(unsigned i=0;i<count;++i)bytes[i]=(dtcHex(line[headers+2*i])<<4)|dtcHex(line[headers+2*i+1]);
  unsigned begin=0,length=count;
  if(headers!=6){if(!count||count>8||bytes[0]>>4||!(bytes[0]&15)||(bytes[0]&15)>count-1){out->malformed=1;continue;}begin=1;length=bytes[0]&15;}
  else{if(!length)continue;--length;}
  const uint8_t *data=bytes+begin;
  if(length>=3&&data[0]==0x7f){out->negative=1;continue;}
  if(length<prefixSize||memcmp(data,prefix,prefixSize))continue;
  if(length!=prefixSize+dataSize){out->malformed=1;continue;}
  uint32_t raw=0;for(unsigned i=0;i<dataSize;++i)raw=(raw<<8)|data[prefixSize+i];
  int duplicate=0;for(unsigned i=0;i<out->count;++i)if(out->rows[i].ecu==ecu){duplicate=1;if(out->rows[i].raw!=raw)out->malformed=1;}
  if(duplicate)continue;
  if(out->count==DTC_ECUS){out->malformed=1;continue;}
  out->rows[out->count].ecu=ecu;out->rows[out->count++].raw=raw;
 }
}
