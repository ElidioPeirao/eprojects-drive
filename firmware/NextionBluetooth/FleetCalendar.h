#pragma once
#include <stdint.h>
typedef struct {unsigned year,month,day;} FleetDate;
static int fleetLeap(unsigned y){return y%4==0&&(y%100!=0||y%400==0);}
static unsigned fleetMonthDays(unsigned y,unsigned m){static const unsigned days[]={31,28,31,30,31,30,31,31,30,31,30,31};return m>=1&&m<=12?days[m-1]+(m==2&&fleetLeap(y)):0;}
static int fleetDateValid(unsigned y,unsigned m,unsigned d){return y>=2000&&y<=2099&&m>=1&&m<=12&&d>=1&&d<=fleetMonthDays(y,m);}
static int fleetDay(unsigned y,unsigned m,unsigned d,uint32_t *out){
 if(!fleetDateValid(y,m,d))return 0;uint32_t n=0;for(unsigned k=2000;k<y;++k)n+=365+fleetLeap(k);for(unsigned k=1;k<m;++k)n+=fleetMonthDays(y,k);*out=n+d-1;return 1;
}
static FleetDate fleetDate(uint32_t day){
 FleetDate out={2000,1,1};if(day>=36525){out.year=out.month=out.day=0;return out;}
 while(day>=365U+fleetLeap(out.year)){day-=365U+fleetLeap(out.year);++out.year;}
 while(day>=fleetMonthDays(out.year,out.month)){day-=fleetMonthDays(out.year,out.month);++out.month;}out.day=day+1;return out;
}
static int fleetAddMonths(uint32_t day,unsigned months,uint32_t *out){
 FleetDate d=fleetDate(day);if(!d.year||months>120)return 0;unsigned n=d.month-1+months;d.year+=n/12;d.month=n%12+1;if(d.year>2099)return 0;
 unsigned max=fleetMonthDays(d.year,d.month);if(d.day>max)d.day=max;return fleetDay(d.year,d.month,d.day,out);
}
typedef struct {uint32_t day,lastTick;uint64_t elapsed;uint8_t confirmed;} FleetClock;
static void fleetClockConfirm(FleetClock *c,uint32_t day,uint32_t now){c->day=day;c->lastTick=now;c->elapsed=0;c->confirmed=day<36525;}
static void fleetClockTick(FleetClock *c,uint32_t now){
 uint32_t delta=now-c->lastTick;c->lastTick=now;if(!c->confirmed)return;c->elapsed+=delta;
 while(c->elapsed>=86400000ULL){c->elapsed-=86400000ULL;if(c->day<36524)++c->day;else c->confirmed=0;}
}
