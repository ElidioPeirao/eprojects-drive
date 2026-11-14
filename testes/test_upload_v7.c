#include <assert.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
 uint32_t fileSize=0;
 char command[192]={0};unsigned used=0,ff=0;bool overflow=false;
 uint32_t feed(uint8_t c) {
  if(c==255){
   if(++ff<3)return 0;
   uint32_t rate=0;
   if(!overflow){
    command[used]=0;
    const char *p=command;
    while(*p==' '||*p=='\r'||*p=='\n')++p;
    if(strncmp(p,"whmi-wri ",9)==0){
     char *end=NULL;
     unsigned long size=strtoul(p+9,&end,10);
     if(end!=p+9&&*end==','&&size>0&&size<=16777216){
      const char *start=end+1;
      unsigned long candidate=strtoul(start,&end,10);
      if(end!=start&&*end==','&&
       (candidate==2400||candidate==4800||candidate==9600||candidate==19200||
        candidate==38400||candidate==57600||candidate==115200))
       {rate=(uint32_t)candidate;fileSize=(uint32_t)size;}
     }
    }
   }
   used=ff=0;overflow=false;return rate;
  }
  if(ff){used=0;overflow=false;ff=0;}
  if(used<sizeof(command)-1)command[used++]=(char)c;else overflow=true;
  return 0;
 }

uint32_t frame(const char *s){while(*s)assert(feed(*s++)==0);assert(feed(255)==0);assert(feed(255)==0);return feed(255);}
int main(){
 assert(frame("connect")==0);
 assert(frame("whmi-wri 3500756,115200,0")==115200);assert(fileSize==3500756);
 assert(frame("whmi-wri 16777216,9600,0")==9600);
 assert(frame("whmi-wri 16777217,115200,0")==0);
 assert(frame("whmi-wri 0,115200,0")==0);
 assert(frame("whmi-wri 100,12345,0")==0);
 assert(frame("whmi-wri 100,115200")==0);
 for(int i=0;i<220;++i)feed('x');
 assert(frame("whmi-wri 100,115200,0")==0);
 assert(frame("whmi-wri 4097,57600,0")==57600);assert(fileSize==4097);
 puts("OK: parser real, limite de flash, enquadramento, overflow e recuperacao");
}
