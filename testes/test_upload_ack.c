#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <assert.h>
uint32_t sent=0;
 uint32_t size=0,committed=0,offset=0,acks=0;
 unsigned remaining=0,shift=0;
 bool ready=false,bad=false;
 void advance(){uint32_t next=committed+4096;committed=next>size?size:next;if(committed>sent)committed=sent;}
 void feed(uint8_t c){
  if(remaining){
   offset|=(uint32_t)c<<shift;shift+=8;
   if(--remaining==0){
    if(offset>size){bad=true;return;}
    if(offset){sent=offset;committed=offset;}else advance();
    ++acks;
   }
   return;
  }
  if(c==5){if(!ready)ready=true;else advance();++acks;}
  else if(c==8&&ready){remaining=4;offset=shift=0;}
 }
 bool complete(){return !bad&&ready&&!remaining&&committed==size&&sent==size;}

void reset(unsigned length){size=length;committed=offset=acks=remaining=shift=0;sent=0;ready=bad=false;}
void position(uint32_t p){feed(8);feed(p&255);feed((p>>8)&255);feed((p>>16)&255);feed((p>>24)&255);}
int main(){
 reset(5000);feed(5);assert(ready&&!committed&&!complete());sent=4096;feed(5);assert(committed==4096&&!complete());sent=5000;feed(5);assert(complete());
 reset(10000);feed(5);sent=4096;position(1288);assert(sent==1288&&committed==1288&&acks==2&&!remaining);
 sent=5384;position(0);assert(committed==5384);position(10001);assert(bad&&!complete());
 reset(4136592);feed(5);sent=4096;position(3932160);assert(committed==sent&&sent==3932160);
 while(sent<size){sent=sent+4096>size?size:sent+4096;feed(5);}
 assert(complete());
 reset(1000);feed(5);sent=1000;feed(8);feed(232);feed(3);feed(0);assert(!complete());feed(0);assert(complete());
 puts("OK: ACK inicial, blocos, salto/recuo, offset contendo 05, rejeicao e fim real.");
 return 0;
}
