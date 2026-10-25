#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
// Somente comandos antes do TFT. Aceita protocolos whmi-wri e whmi-wris.
struct NxUploadProbe {
 uint32_t fileSize=0;bool fast=false;
 char command[192]={0};unsigned used=0,ff=0;bool overflow=false;
 uint32_t feed(uint8_t c){
  if(c==255){
   if(++ff<3)return 0;
   uint32_t rate=0;
   if(!overflow){
    command[used]=0;const char *p=command;
    while(*p==' '||*p=='\r'||*p=='\n')++p;
    const char *address=p;while(*p>='0'&&*p<='9')++p;
    if(p>address&&*p=='-')++p;else p=address;
    bool candidateFast=false;const char *sizeStart=nullptr;
    if(strncmp(p,"whmi-wri ",9)==0)sizeStart=p+9;
    else if(strncmp(p,"whmi-wris ",10)==0){sizeStart=p+10;candidateFast=true;}
    if(sizeStart){
     char *end=nullptr;unsigned long size=strtoul(sizeStart,&end,10);
     if(end!=sizeStart&&*end==','&&size>0&&size<=16777216){
      const char *start=end+1;unsigned long baud=strtoul(start,&end,10);
      if(end!=start&&*end==','&&end[1]&&
       (baud==2400||baud==4800||baud==9600||baud==19200||baud==38400||baud==57600||baud==115200)){
        rate=(uint32_t)baud;fileSize=(uint32_t)size;fast=candidateFast;
      }
     }
    }
   }
   used=ff=0;overflow=false;return rate;
  }
  if(ff){used=0;overflow=false;ff=0;}
  // Preambulo NUL do Editor nao faz parte do texto do comando.
  if(c==0&&used==0)return 0;
  if(used<sizeof(command)-1)command[used++]=(char)c;else overflow=true;
  return 0;
 }
};
