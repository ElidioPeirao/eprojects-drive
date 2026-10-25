#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stddef.h>
#include "RaceEngine.h"
// Inteiros evitam arredondar 0,999 para 1,00 antes de completar um segundo.
static void raceFormatTime(uint32_t ms,int present,char *out,size_t size){
 if(!present){snprintf(out,size,"---");return;}
 uint32_t cs=ms/10U;
 snprintf(out,size,"%lu.%02lu",(unsigned long)(cs/100U),(unsigned long)(cs%100U));
}
static void raceClearHistory(RaceEngine *r){
 unsigned enabled=r->enabled;
 memset(r->records,0,sizeof(r->records));
 raceEnable(r,enabled);
 ++r->revision;
}
typedef struct {unsigned armed;uint32_t at;} RaceDeleteConfirm;
static int raceDeleteExpired(const RaceDeleteConfirm *c,uint32_t now){
 return c->armed&&(uint32_t)(now-c->at)>=5000U;
}
static int raceDeletePress(RaceDeleteConfirm *c,uint32_t now){
 if(c->armed&&!raceDeleteExpired(c,now)){c->armed=0;return 1;}
 c->armed=1;c->at=now;return 0;
}
