#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "../firmware/NextionBluetooth/RaceEngine.h"
static void stopped(RaceEngine *r,uint32_t at){raceSample(r,1,0,at);raceSample(r,1,0,at+300);assert(r->ready);}
int main(void){
 RaceEngine r={0};raceEnable(&r,1);
 raceSample(&r,1,30,1000);assert(!r.ready&&!r.running);
 raceSample(&r,1,100,2000);assert(!r.running&&!r.records[RACE_0100].lastMs);
 // Ready requires two zero samples and a 300ms stable interval.
 raceEnable(&r,1);raceSample(&r,1,0,3000);assert(!r.ready);
 raceSample(&r,1,0,3299);assert(!r.ready);raceSample(&r,1,0,3300);assert(r.ready);
 for(unsigned v=1;v<=210;++v)raceSample(&r,1,v,3300+v*100);
 assert(!r.ready&&!r.running&&!r.rolling);
 assert(r.records[RACE_060].lastMs==5950);
 assert(r.records[RACE_0100].lastMs==9950);
 assert(r.records[RACE_100200].lastMs==10000);
 assert(r.records[RACE_EIGHTH].lastMs>11900&&r.records[RACE_EIGHTH].lastMs<12100);
 assert(r.records[RACE_QUARTER].lastMs>16900&&r.records[RACE_QUARTER].lastMs<17100);
 assert(r.records[RACE_QUARTER].lastTrap10>1690&&r.records[RACE_QUARTER].lastTrap10<1710);
 uint32_t best=r.records[RACE_0100].bestMs;
 RaceStore store;raceStore(&r,&store);RaceEngine restored={0};
 assert(raceLoad(&restored,&store));assert(restored.records[RACE_0100].bestMs==best);
 store.checksum^=1;assert(!raceLoad(&restored,&store));store.checksum^=1;
 store.records[0].bestMs=store.records[0].lastMs+1;store.checksum=raceChecksum(&store);assert(!raceLoad(&restored,&store));
 // New launch is automatic; slower trial changes last, preserves best.
 raceEnable(&r,1);stopped(&r,30000);
 for(unsigned v=1;v<=100;++v)raceSample(&r,1,v,30300+v*110);
 assert(r.records[RACE_0100].lastMs==10945&&r.records[RACE_0100].bestMs==best);
 assert(r.records[RACE_0100].runs==2);
 raceEnable(&r,1);stopped(&r,50000);
 raceSample(&r,1,5,50400);assert(r.running&&!r.ready);
 raceTick(&r,51601);assert(!r.valid&&!r.running&&!r.ready);
 raceSample(&r,1,100,51700);assert(!r.running&&r.records[RACE_0100].runs==2);
 // Invalid sample, discontinuity, duplicate and reversed timestamps cannot produce laps.
 raceEnable(&r,1);stopped(&r,60000);raceSample(&r,1,1,60400);assert(r.running);
 raceSample(&r,0,0,60500);assert(!r.running&&!r.ready);
 stopped(&r,61000);raceSample(&r,1,100,61301);assert(!r.valid&&!r.running);
 raceEnable(&r,1);stopped(&r,70000);raceSample(&r,1,1,70400);uint32_t last=r.lastAt;
 raceSample(&r,1,99,70400);assert(r.lastAt==last&&r.lastSpeed==1);
 raceSample(&r,1,99,70399);assert(r.lastAt==last&&r.lastSpeed==1);
 // Crossing interpolation: the threshold lies between two valid readings.
 RaceEngine interp={0};raceEnable(&interp,1);stopped(&interp,0);
 for(unsigned v=2;v<=102;v+=2)raceSample(&interp,1,v,300+v*50);
 assert(interp.records[RACE_0100].lastMs==4950);
 // Rolling 100-200 does not require a standing launch; never invents a 0-100.
 RaceEngine roll={0};raceEnable(&roll,1);
 raceSample(&roll,1,90,1000);raceSample(&roll,1,110,1400);
 assert(roll.rolling&&!roll.running);
 for(unsigned v=120;v<=200;v+=10)raceSample(&roll,1,v,1400+(v-110)*20);
 assert(roll.records[RACE_100200].lastMs==2000&&!roll.records[RACE_0100].lastMs);
 // Stop before reaching 100 leaves the last successful result intact.
 raceEnable(&r,1);stopped(&r,90000);raceSample(&r,1,10,90500);raceSample(&r,1,0,90700);
 assert(!r.running&&!r.ready&&r.records[RACE_0100].runs==2);
 raceSample(&r,1,0,91000);assert(r.ready);
 // Millis rollover is valid for durations and arming.
 RaceEngine wrap={0};raceEnable(&wrap,1);stopped(&wrap,UINT32_MAX-400);
 for(unsigned v=1;v<=100;++v)raceSample(&wrap,1,v,(uint32_t)(UINT32_MAX-100+v*100));
 assert(wrap.records[RACE_0100].lastMs==9950);
 // Disabling freezes timing but preserves stored results.
 unsigned revision=r.revision;raceEnable(&r,0);raceSample(&r,1,200,100000);assert(r.revision==revision);
 printf("PASS Racing: READY, 0-60/100/100-200, 1/8 e 1/4, melhor/ultimo, NVS, perda de dados, interpolacao, abortar e rollover.\n");
 return 0;
}
