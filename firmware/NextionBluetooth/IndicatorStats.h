#pragma once
#include <stdint.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
// Media aritmetica de amostras validas, nas unidades inteiras internas de cada PID.
typedef struct {int32_t low,high;int64_t sum;uint32_t count;} IndicatorStats;
static void indicatorClear(IndicatorStats *s){memset(s,0,sizeof(*s));}
static int indicatorSample(IndicatorStats *s,int32_t value,int valid){
 if(!valid||s->count==UINT32_MAX)return 0;
 if(!s->count)s->low=s->high=value;
 else {if(value<s->low)s->low=value;if(value>s->high)s->high=value;}
 // UINT32_MAX * qualquer int32_t cabe em int64_t, inclusive INT32_MIN.
 s->sum+=(int64_t)value;++s->count;return 1;
}
static void indicatorMean(const IndicatorStats *s,unsigned decimals,char *out,unsigned size){
 if(!s->count){snprintf(out,size,"---");return;}
 double base=decimals==2?100.0:decimals==1?10.0:1.0;
 unsigned precision=decimals?decimals:1;
 double mean=(double)s->sum/(double)s->count/base;
 double half=precision==2?0.005:0.05;if(mean<half&&mean>-half)mean=0;
 snprintf(out,size,"%.*f",(int)precision,mean);
}
typedef struct {int16_t x,y,w,h;} IndicatorBox;
static int indicatorContains(IndicatorBox b,int x,int y){return x>=b.x&&y>=b.y&&x<b.x+b.w&&y<b.y+b.h;}
static const IndicatorBox INDICATOR_CARDS[6][6]={
 {{8,48,464,217}},
 {{8,48,228,217},{244,48,228,217}},
 {{8,48,149,217},{165,48,149,217},{322,48,150,217}},
 {{8,48,228,104},{244,48,228,104},{8,160,228,105},{244,160,228,105}},
 {{8,48,149,104},{165,48,149,104},{322,48,150,104},{8,160,228,105},{244,160,228,105}},
 {{8,48,149,104},{165,48,149,104},{322,48,150,104},{8,160,149,105},{165,160,149,105},{322,160,150,105}}
};
static int indicatorCardAt(int page,int x,int y){
 if(page<3||page>8)return -1;
 unsigned n=(unsigned)page-2;for(unsigned i=0;i<n;++i)if(indicatorContains(INDICATOR_CARDS[page-3][i],x,y))return (int)i;
 return -1;
}
enum { INDICATOR_IGNORE=0,INDICATOR_CLOSE=1,INDICATOR_RESET=2 };
static unsigned indicatorPopupAt(int x,int y){
 if(indicatorContains((IndicatorBox){416,46,48,30},x,y)||indicatorContains((IndicatorBox){20,235,118,30},x,y))return INDICATOR_CLOSE;
 if(indicatorContains((IndicatorBox){342,235,118,30},x,y))return INDICATOR_RESET;
 return INDICATOR_IGNORE;
}
