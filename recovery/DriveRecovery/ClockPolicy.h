#pragma once
#include <stdint.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
namespace ClockPolicy {
constexpr uint32_t Minimum=1735689600UL;
inline bool usable(int64_t value,uint32_t built){return value>=Minimum&&value>=(int64_t)built-172800&&value<=(int64_t)built+315576000;}
inline uint32_t seed(uint32_t built,uint32_t saved){if(!usable(built,built))return 0;return usable(saved,built)&&saved>built?saved:built;}
inline bool serverDate(const char*date,uint32_t built,uint32_t&out){
 if(!date||strlen(date)>40)return false;char dayName[4]={},month[4]={},zone[4]={},extra=0;int d,y,hh,mm,ss;
 if(sscanf(date,"%3s, %d %3s %d %d:%d:%d %3s %c",dayName,&d,month,&y,&hh,&mm,&ss,zone,&extra)!=8||strcmp(zone,"GMT"))return false;
 const char*months[]={"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};int mon=-1;for(int i=0;i<12;i++)if(!strcmp(month,months[i]))mon=i;
 if(mon<0||y<2025||y>2100||d<1||d>31||hh<0||hh>23||mm<0||mm>59||ss<0||ss>59)return false;
 struct tm t={};t.tm_year=y-1900;t.tm_mon=mon;t.tm_mday=d;t.tm_hour=hh;t.tm_min=mm;t.tm_sec=ss;t.tm_isdst=0;
 // configTime(0,0,...) sets UTC before the HTTPS request; reject normalized invalid dates.
 time_t value=mktime(&t);if(t.tm_mday!=d||t.tm_mon!=mon||!usable(value,built))return false;out=(uint32_t)value;return true;
}
}
