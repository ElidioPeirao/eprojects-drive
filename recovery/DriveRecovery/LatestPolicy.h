#pragma once
#include "UpdateExperience.h"
namespace LatestPolicy {
enum Decision{CheckComponents,NoUpdate,Invalid};
inline int compare(SdExperience::Version a,SdExperience::Version b){if(a.major!=b.major)return a.major>b.major?1:-1;if(a.minor!=b.minor)return a.minor>b.minor?1:-1;if(a.patch!=b.patch)return a.patch>b.patch?1:-1;return 0;}
inline Decision decide(const char*remote,const char*current,const char*maintenance=nullptr){
 SdExperience::Version r,c,m;if(!SdExperience::parse(remote,r)||r.major<3)return Invalid;
 bool known=SdExperience::parse(current,c);if(SdExperience::parse(maintenance,m)&&(!known||compare(m,c)>0)){c=m;known=true;}
 return known&&compare(c,r)>0?NoUpdate:CheckComponents; // Equal release still validates display and maintenance.
}
}
