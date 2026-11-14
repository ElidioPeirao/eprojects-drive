#pragma once
#include <stdint.h>
#include "UpdatePolicy.h"
namespace SdExperience {
struct Version {uint16_t major,minor,patch;};
inline bool parse(const char*s,Version&out){
 if(!s)return false;if(*s=='v')++s;uint16_t parts[3];
 for(unsigned i=0;i<3;i++){if(*s<'0'||*s>'9')return false;const char*start=s;uint32_t n=0;while(*s>='0'&&*s<='9'){n=n*10+(*s++-'0');if(n>65535)return false;}if(s-start>1&&*start=='0')return false;parts[i]=n;if(i<2){if(*s++!='.')return false;}else if(*s)return false;}
 out={parts[0],parts[1],parts[2]};return true;
}
inline bool supported(const char*s){Version v;return parse(s,v)&&v.major>=3;}
inline bool same(const char*a,const char*b){Version x,y;return parse(a,x)&&parse(b,y)&&x.major==y.major&&x.minor==y.minor&&x.patch==y.patch;}
struct Estimate {uint32_t download,system,screen,verification,total;};
inline uint32_t ceildiv(uint64_t n,uint32_t d){return d?(uint32_t)((n+d-1)/d):0;}
inline Estimate estimate(SdPolicy::Plan plan,uint32_t fw,uint32_t hmi,uint32_t downloadBytes,uint32_t networkRate,uint32_t maintenanceBytes=0){
 if(!plan.firmware&&!plan.hmi&&!plan.maintenance)return {};
 if(networkRate<4096)networkRate=4096;if(networkRate>2097152)networkRate=2097152;
 Estimate e={};e.download=downloadBytes?ceildiv(downloadBytes,networkRate)+4:0;
 e.system=plan.firmware?ceildiv(fw,65536)+8:0;
 // UART uses ten bits/byte; eleven includes a 10% margin for block ACKs.
 e.screen=plan.hmi?ceildiv((uint64_t)hmi*11,115200)+12:0;
 e.verification=ceildiv((plan.firmware?(uint64_t)fw:0)+(plan.hmi?(uint64_t)hmi:0),200000)+4;
 if(plan.maintenance){e.system+=ceildiv(maintenanceBytes,65536)+15;e.verification+=ceildiv(maintenanceBytes,200000);}
 e.total=e.download+e.system+e.screen+e.verification+10;return e;
}
}
