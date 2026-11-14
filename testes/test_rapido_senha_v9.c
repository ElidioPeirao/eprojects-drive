#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../firmware/NextionBluetooth/PollPlan.h"
#include "../firmware/NextionBluetooth/UpdateAccess.h"
static void enter(UpdateAccess *a,const char *pin,uint32_t now){
 updateOpen(a,now);for(unsigned i=0;pin[i];++i)updateDigit(a,pin[i],now);
}
int main(void){
 UpdateAccess a={0};
 assert(!updateConsume(&a,0));assert(!updateSubmit(&a,0));
 enter(&a,"1812",100);assert(updateSubmit(&a,100));assert(updateGranted(&a,30099));assert(!updateGranted(&a,30100));
 assert(!updateConsume(&a,30100));
 enter(&a,"1812",40000);assert(updateSubmit(&a,40000));assert(updateConsume(&a,40001));assert(!updateConsume(&a,40001));
 for(unsigned i=0;i<3;++i){enter(&a,"0000",50000+i);assert(!updateSubmit(&a,50000+i));}
 assert(updateLocked(&a,50003));enter(&a,"1812",50003);assert(!updateSubmit(&a,50003));
 assert(!updateLocked(&a,80002));enter(&a,"1812",80003);assert(updateSubmit(&a,80003));updateClear(&a);
 enter(&a,"1812",100000);assert(!updateExpired(&a,189999));assert(updateExpired(&a,190000));updateClear(&a);
 enter(&a,"18120",200000);updateErase(&a);assert(updateSubmit(&a,200000));updateClear(&a);
 enter(&a,"1812",0xfffffff0U);assert(updateSubmit(&a,0xfffffff0U));assert(updateConsume(&a,0x100U));
 enter(&a,"123456789",300000);assert(a.used==8);assert(!updateDigit(&a,'X',300000));assert(!updateSubmit(&a,300000));
 assert(!updatePinMatches("1812junk"));assert(!updatePinMatches(""));assert(!updatePinMatches(" 1812"));
 unsigned ids[6]={0,1};int32_t v[6]={0};
 assert(pollDecodeBatch("010C0D\rSEARCHING...\r410C1F400D64\r>",ids,2,v));assert(v[0]==2000&&v[1]==100);
 assert(pollDecodeBatch("410D640C1F40\r>",ids,2,v));assert(v[0]==2000&&v[1]==100);
 unsigned official[4]={6,2,7,0};
 assert(pollDecodeBatch("00A\r0:41043F05440B\r1:210C17B8000000\r>",official,4,v));
 assert(v[0]==247&&v[1]==28&&v[2]==33&&v[3]==1518);
 const char *bad[]={"410C1F40\r>","410C1F400D\r>","410C1F400C1F40\r>","NO DATA\r>","?\r>","STOPPED\r>","410C1F400D640A01\r>","410C1F40\r410D64\r>","00A\r0:41043F05440B\r>","00A\r0:41043F05440B\r00A\r0:41043F05440B\r1:210C17B8000000\r>","00A\r0:41043F05440B\r2:210C17B8000000\r>"};
 for(unsigned i=0;i<sizeof(bad)/sizeof(bad[0]);++i){v[0]=123456;assert(!pollDecodeBatch(bad[i],ids,2,v));assert(v[0]==123456);}
 assert(!pollDecodeBatch("410C1F400D64",ids,0,v));assert(!pollDecodeBatch("410C1F400D64",ids,7,v));
 ids[1]=99;assert(!pollDecodeBatch("410C1F400D64",ids,2,v));ids[1]=0;assert(!pollDecodeBatch("410C1F400D64",ids,2,v));ids[1]=1;
 unsigned masks=0;
 for(uint32_t mask=1;mask<=65535UL;++mask){
  for(unsigned limit=1;limit<=6;limit+=5){
   PollPlan plan;pollReset(&plan);unsigned seen=0;
   for(uint32_t now=0;now<6000;now+=80){
    unsigned pick[6]={0},n=pollChoose(&plan,mask,now,limit,pick);assert(n<=limit);uint32_t row=0;
    for(unsigned j=0;j<n;++j){
     unsigned id=pick[j];assert(id<SIGNAL_COUNT&&(mask&(1UL<<id))&&!(row&(1UL<<id)));
     if((POLL_TEMPERATURE_MASK&(1UL<<id))&&(plan.seen&(1UL<<id)))assert((uint32_t)(now-plan.last[id])>=2000);
     row|=1UL<<id;seen|=1UL<<id;pollMark(&plan,id,now);
    }
   }
   assert((seen&mask)==mask);
  }++masks;
 }
 PollPlan wrap;pollReset(&wrap);pollMark(&wrap,2,0xfffffff0U);assert(!pollColdDue(&wrap,2,1000));assert(pollColdDue(&wrap,2,2000));
 printf("PASS: senha, bloqueio, expiracao, uso unico, wrap; %u selecoes x lotes 1/6; parser CAN e rejeicao de respostas incompletas/intercaladas.\n",masks);
 return 0;
}
