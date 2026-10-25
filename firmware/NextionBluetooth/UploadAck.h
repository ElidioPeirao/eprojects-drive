#pragma once
#include <stdint.h>
// Reconhece 05 e 08+offset(LE), sem confundir bytes do offset com ACKs.
struct NxUploadAck {
 uint32_t size=0,committed=0,offset=0,acks=0;
 unsigned remaining=0,shift=0;
 bool ready=false,bad=false;
 void advance(uint32_t sent){uint32_t next=committed+4096;committed=next>size?size:next;if(committed>sent)committed=sent;}
 void feed(uint8_t c,uint32_t &sent){
  if(remaining){
   offset|=(uint32_t)c<<shift;shift+=8;
   if(--remaining==0){
    if(offset>size){bad=true;return;}
    if(offset){sent=offset;committed=offset;}else advance(sent);
    ++acks;
   }
   return;
  }
  if(c==5){if(!ready)ready=true;else advance(sent);++acks;}
  else if(c==8&&ready){remaining=4;offset=shift=0;}
 }
 bool complete(uint32_t sent)const{return !bad&&ready&&!remaining&&committed==size&&sent==size;}
};
