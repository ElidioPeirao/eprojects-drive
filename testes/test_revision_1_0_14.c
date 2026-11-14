#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../firmware/NextionBluetooth/RaceDisplay.h"
int main(void){
 char text[24];
 struct {unsigned ms;const char *expected;} cases[]={{0,"0.00"},{1,"0.00"},{9,"0.00"},{10,"0.01"},{99,"0.09"},{100,"0.10"},{999,"0.99"},{1000,"1.00"},{9400,"9.40"},{9999,"9.99"},{10000,"10.00"},{120000,"120.00"},{4294967295U,"4294967.29"}};
 for(unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);++i){raceFormatTime(cases[i].ms,1,text,sizeof(text));assert(!strcmp(text,cases[i].expected));}
 for(unsigned ms=0;ms<=120000;++ms){raceFormatTime(ms,1,text,sizeof(text));unsigned sec=999,cs=999;assert(sscanf(text,"%u.%u",&sec,&cs)==2);assert(sec==ms/1000&&cs==(ms/10)%100);if(ms<1000)assert(text[0]=='0'&&text[1]=='.');}
 raceFormatTime(0,0,text,sizeof(text));assert(!strcmp(text,"---"));
 RaceEngine r={0};raceEnable(&r,1);raceRecord(&r,RACE_0100,9400,0);raceEnable(&r,1);assert(r.records[RACE_0100].bestMs==9400);
 RaceDeleteConfirm c={0};assert(!raceDeletePress(&c,100));assert(r.records[RACE_0100].bestMs==9400);assert(raceDeletePress(&c,200));unsigned rev=r.revision;raceClearHistory(&r);assert(r.revision==rev+1&&r.enabled&&r.records[RACE_0100].runs==0);RaceStore store;raceStore(&r,&store);assert(raceLoad(&r,&store));
 assert(!raceDeletePress(&c,1000));assert(raceDeleteExpired(&c,6000));assert(!raceDeletePress(&c,6000));assert(raceDeletePress(&c,6001));
 c.armed=0;assert(!raceDeletePress(&c,0xffffff00U));assert(raceDeletePress(&c,50));
 puts("PASS: 120001 timestamps, leading zero, truncation, rearm preserving records, confirmed reset, expiry and millis wrap.");
 return 0;
}
