#include <assert.h>
#include <stdio.h>
#include "../firmware/NextionBluetooth/ShiftLights.h"
#include "../firmware/NextionBluetooth/RacingPoll.h"
int main(void){
 unsigned level=0;
 for(int rpm=0;rpm<=8000;++rpm){
  level=shiftLevel(level,rpm,1);unsigned expected=rpm/1000;if(expected>6)expected=6;
  assert(level==expected);assert(shiftMask(level)==((1U<<expected)-1U));
 }
 assert(shiftLevel(6,6000,1)==6);
 assert(shiftLevel(6,5920,1)==6);assert(shiftLevel(6,5919,1)==5);
 for(unsigned i=1;i<=6;++i){
  assert(shiftLevel(i,(int)i*1000-80,1)==i);
  assert(shiftLevel(i,(int)i*1000-81,1)==i-1);
  assert(shiftLevel(i-1,(int)i*1000,1)==i);
 }
 assert(shiftLevel(6,0,1)==0);assert(shiftLevel(6,8000,0)==0);assert(shiftLevel(6,-1,1)==0);
 unsigned ids[6]={0},speed=0,rpm=0,throttle=0;
 uint32_t all=(1UL<<0)|(1UL<<1)|(1UL<<5);
 for(unsigned seq=0;seq<50;++seq){
  unsigned n=racingChoose(all,seq,0,ids);assert(n==1);
  speed+=ids[0]==1;rpm+=ids[0]==0;throttle+=ids[0]==5;
 }
 assert(speed==40&&rpm==9&&throttle==1);
 speed=rpm=throttle=0;
 for(unsigned seq=0;seq<50;++seq){
  unsigned n=racingChoose(all,seq,1,ids);
  if(seq==49){assert(n==1&&ids[0]==5);++throttle;}
  else {assert(n==2&&ids[0]==1&&ids[1]==0);++speed;++rpm;}
 }
 assert(speed==49&&rpm==49&&throttle==1);
 for(unsigned mask=0;mask<=63;++mask){
  for(unsigned seq=0;seq<50;++seq)for(int batch=0;batch<2;++batch){
   unsigned n=racingChoose(mask,seq,batch,ids);assert(n<=2);
   for(unsigned i=0;i<n;++i){assert(ids[i]<SIGNAL_COUNT&&(mask&(1UL<<ids[i])));if(i)assert(ids[i]!=ids[0]);}
   assert((n>0)==((mask&all)!=0));
  }
 }
 int32_t values[6];unsigned pair[2]={1,0};
 assert(pollDecodeBatch("410D640C5DC0\r>",pair,2,values));assert(values[0]==100&&values[1]==6000);
 printf("PASS V11: 0..8000 RPM, seis limites/histerese, falta de dados, 64 combinacoes de sinais Racing, CAN velocidade/RPM e fallback.\n");
 return 0;
}
