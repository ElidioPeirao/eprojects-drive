#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#define DTC_LIMIT 64
#define DTC_ECUS 8
#define DTC_PAYLOAD 258
typedef struct {uint32_t ecu;uint16_t value;} DtcEntry;
typedef struct {
 DtcEntry entries[DTC_LIMIT];unsigned count,positive,reported;
 int malformed,truncated,unsupported,noData,negative,milKnown,milOn;
} DtcResult;
typedef struct {uint32_t ecu;uint8_t data[DTC_PAYLOAD];unsigned need,used,next;int active;} DtcFrame;
static int dtcHex(char c){c=(char)toupper((unsigned char)c);return c>='0'&&c<='9'?c-'0':c>='A'&&c<='F'?c-'A'+10:-1;}
static void dtcFormat(uint16_t value,char out[6]){
 static const char group[]="PCBU",hex[]="0123456789ABCDEF";
 out[0]=group[value>>14];out[1]='0'+((value>>12)&3);out[2]=hex[(value>>8)&15];out[3]=hex[(value>>4)&15];out[4]=hex[value&15];out[5]=0;
}
static void dtcAdd(DtcResult *r,uint32_t ecu,uint16_t value){
 if(!value)return;
 for(unsigned i=0;i<r->count;++i)if(r->entries[i].ecu==ecu&&r->entries[i].value==value)return;
 if(r->count>=DTC_LIMIT){r->truncated=1;return;}
 r->entries[r->count].ecu=ecu;r->entries[r->count++].value=value;
}
static void dtcPayload(DtcResult *r,uint32_t ecu,const uint8_t *p,unsigned n,unsigned service,int can){
 if(n>=3&&p[0]==0x7f&&p[1]==service){r->negative=1;if(p[2]==0x11||p[2]==0x12||p[2]==0x31)r->unsupported=1;return;}
 if(!n||p[0]!=(service+0x40))return;
 if(service==4){++r->positive;return;}
 if(service==1){
  if(n<6||p[1]!=1){r->malformed=1;return;}
  r->milKnown=1;r->milOn|=!!(p[2]&128);r->reported+=p[2]&127;++r->positive;return;
 }
 unsigned start=can?2:1,count=0;
 if(n<start||(!can&&n<3)){r->malformed=1;return;}
 if(can){count=p[1];if(count>(n-start)/2){r->malformed=1;return;}}
 else {if((n-start)%2){r->malformed=1;return;}count=(n-start)/2;}
 ++r->positive;
 for(unsigned i=0;i<count;++i)dtcAdd(r,ecu,((unsigned)p[start+2*i]<<8)|p[start+2*i+1]);
}
// headers=0 para legado ATH0; 3/8 nibbles para CAN 11/29 bits ATH1.
// CAN reagrupado por ECU e por sequencia ISO-TP; nunca concatena modulos.
static void dtcParse(const char *reply,unsigned service,unsigned headers,DtcResult *r){
 memset(r,0,sizeof(*r));DtcFrame frames[DTC_ECUS];memset(frames,0,sizeof(frames));
 const char *p=reply;
 while(*p){
  char line[160];unsigned used=0;int valid=1;
  while(*p=='\r'||*p=='\n'||*p=='>')++p;
  while(*p&&*p!='\r'&&*p!='\n'&&*p!='>'){
   char c=(char)toupper((unsigned char)*p++);
   if(isspace((unsigned char)c))continue;
   if(used<sizeof(line)-1)line[used++]=c;else valid=0;
  }
  line[used]=0;
  if(!strcmp(line,"NODATA")){r->noData=1;continue;}
  if(!strcmp(line,"?")){r->unsupported=1;continue;}
  if(!strcmp(line,"STOPPED")||strstr(line,"ERROR")||!strcmp(line,"UNABLETOCONNECT")||strstr(line,"BUFFERFULL")){r->malformed=1;continue;}
  for(unsigned i=0;i<used;++i)if(dtcHex(line[i])<0)valid=0;
  if(!valid||used<=headers||(used-headers)%2)continue;
  uint32_t ecu=0;for(unsigned i=0;i<headers;++i)ecu=(ecu<<4)|(unsigned)dtcHex(line[i]);
  uint8_t bytes[80];unsigned n=(used-headers)/2;
  if(n>sizeof(bytes)){r->malformed=1;continue;}
  for(unsigned i=0;i<n;++i)bytes[i]=(dtcHex(line[headers+2*i])<<4)|dtcHex(line[headers+2*i+1]);
  if(!headers){dtcPayload(r,0,bytes,n,service,0);continue;}
  if(n<1||n>8){r->malformed=1;continue;}
  unsigned kind=bytes[0]>>4;
  if(kind==0){
   unsigned length=bytes[0]&15;
   if(!length||length>n-1){r->malformed=1;continue;}
   dtcPayload(r,ecu,bytes+1,length,service,1);
  }else if(kind==1){
   if(n<3){r->malformed=1;continue;}
   unsigned length=((bytes[0]&15)<<8)|bytes[1];int slot=-1;
   for(unsigned i=0;i<DTC_ECUS;++i)if(frames[i].active&&frames[i].ecu==ecu){slot=(int)i;r->malformed=1;break;}
   if(slot<0)for(unsigned i=0;i<DTC_ECUS;++i)if(!frames[i].active){slot=(int)i;break;}
   if(slot<0||length>DTC_PAYLOAD||length<=n-2){r->malformed=1;continue;}
   DtcFrame *f=&frames[slot];f->ecu=ecu;f->need=length;f->used=n-2;f->next=1;f->active=1;memcpy(f->data,bytes+2,n-2);
  }else if(kind==2){
   int slot=-1;for(unsigned i=0;i<DTC_ECUS;++i)if(frames[i].active&&frames[i].ecu==ecu){slot=(int)i;break;}
   if(slot<0){r->malformed=1;continue;}
   DtcFrame *f=&frames[slot];
   if((bytes[0]&15)!=f->next||n<2){r->malformed=1;f->active=0;continue;}
   unsigned count=f->need-f->used;if(count>n-1)count=n-1;
   memcpy(f->data+f->used,bytes+1,count);f->used+=count;f->next=(f->next+1)&15;
   if(f->used==f->need){dtcPayload(r,ecu,f->data,f->used,service,1);f->active=0;}
  }else r->malformed=1;
 }
 for(unsigned i=0;i<DTC_ECUS;++i)if(frames[i].active)r->malformed=1;
}
enum DtcState {DTC_UNREAD,DTC_READING,DTC_OK,DTC_NO_RESPONSE,DTC_UNSUPPORTED,DTC_ERROR,DTC_CANCELLED,DTC_PARTIAL};
static unsigned dtcState(const DtcResult *r){
 if(r->positive)return r->malformed||r->truncated||r->negative||r->noData?DTC_PARTIAL:DTC_OK;
 return r->unsupported?DTC_UNSUPPORTED:r->malformed||r->negative?DTC_ERROR:DTC_NO_RESPONSE;
}

static unsigned dtcProtocol(const char *reply){
 const char *p=reply;
 while(*p){
  char line[20];unsigned n=0;
  while(*p=='\r'||*p=='\n'||*p=='>')++p;
  while(*p&&*p!='\r'&&*p!='\n'&&*p!='>'){if(!isspace((unsigned char)*p)&&n<sizeof(line)-1)line[n++]=(char)toupper((unsigned char)*p);++p;}line[n]=0;
  unsigned i=(n==2&&line[0]=='A')?1:0;
  if(n-i==1&&line[i]>='1'&&line[i]<='9')return line[i]-'0';
 }
 return 0;
}
