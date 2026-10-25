#pragma once
#include <stdint.h>
#include <string.h>
#include "FleetCalendar.h"
static int fleetParseNumber(const char *s,unsigned decimals,uint32_t maximum,uint32_t *out){
 if(!s||!*s||decimals>3)return 0;uint64_t n=0;unsigned fraction=0,digits=0;int separator=0;
 for(;*s;++s){if(*s==','||*s=='.'){if(separator||!decimals)return 0;separator=1;continue;}if(*s<'0'||*s>'9'||(separator&&fraction==decimals))return 0;n=n*10+(*s-'0');if(n>maximum)return 0;++digits;if(separator)++fraction;}
 if(!digits)return 0;for(;fraction<decimals;++fraction){n*=10;if(n>maximum)return 0;}*out=(uint32_t)n;return 1;
}
static int fleetParseDate(const char *s,uint32_t *day){
 if(!s||strlen(s)!=8)return 0;unsigned n=0;for(unsigned i=0;i<8;++i){if(s[i]<'0'||s[i]>'9')return 0;n=n*10+s[i]-'0';}
 return fleetDay(n%10000,n/10000%100,n/1000000,day);
}
