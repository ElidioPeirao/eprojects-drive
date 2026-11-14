#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../firmware/NextionBluetooth/Signals.h"
static void check(unsigned i,const char *reply,int32_t expected,const char *formatted){
 int32_t v=0;char out[32];assert(signalDecode(reply,i,&v)&&v==expected);
 signalFormat(i,v,out,sizeof(out));assert(strcmp(out,formatted)==0);
}
int main(void){
 check(0,"410C1AF8",1726,"1726");check(1,"41 0D 44",68,"68");
 check(2,"410584",92,"92");check(2,"410500",-40,"-40");
 check(3,"415C8E",102,"102");check(4,"410F4E",38,"38");
 check(5,"411157",341,"34.1");check(6,"41046B",419,"41.9");
 check(7,"410B65",101,"1.01");check(8,"41423714",1410,"14.10");
 check(9,"41100744",1860,"18.60");check(10,"410EAC",220,"22.0");
 check(10,"410E00",-640,"-64.0");check(11,"412F80",501,"50.1");
 check(12,"411F09D8",2520,"2520");check(13,"410A64",300,"3.00");check(14,"414644",28,"28");
 int32_t v;assert(!signalDecode("410D44",0,&v));assert(!signalDecode("NO DATA",3,&v));
 assert(!signalDecode("415C",3,&v));assert(!signalDecode("415C8E",15,&v));
 uint32_t maps[3]={(1UL<<20)|(1UL<<19)|1,(1UL<<17)|1,(1UL<<30)|(1UL<<4)};
 uint32_t caps=signalCapabilities(maps,7);
 assert((caps&3)==3&&(caps&(1UL<<3))&&(caps&(1UL<<8))&&(caps&(1UL<<11)));
 assert(!(caps&(1UL<<2)));assert(signalKnown(7)==ALL_SIGNAL_MASK);
 assert(!(signalKnown(1)&(1UL<<3)));
 assert(signalNext(0,0)==-1&&signalNext(3,0)==0&&signalNext(3,1)==1&&signalNext(3,2)==0);
 unsigned count=0;
 for(unsigned i=0;i<SIGNAL_COUNT;++i){
  if(i==15||!SIGNALS[i].bytes)continue;
  unsigned max=SIGNALS[i].bytes==1?255:65535;
  for(unsigned raw=0;raw<=max;raw+=SIGNALS[i].bytes==1?1:257){
   char reply[32];snprintf(reply,sizeof(reply),SIGNALS[i].bytes==1?"41%02X%02X":"41%02X%04X",SIGNALS[i].pid,raw);
   assert(signalDecode(reply,i,&v));
   assert(v==(int32_t)(((int64_t)raw*SIGNALS[i].mul)/SIGNALS[i].div+SIGNALS[i].offset));
   ++count;
  }
 }
 for(uint32_t mask=1;mask<=65535UL;++mask){
  unsigned start=0;
  for(unsigned j=0;j<signalCount(mask)*2;++j){
   int index=signalNext(mask,start);assert(index>=0&&(mask&(1UL<<index)));start=(index+1)%SIGNAL_COUNT;
  }
 }
 printf("OK: %u conversoes, 65535 selecoes, suporte por bloco e ordem de consulta.\n",count);
 return 0;
}
