#include "../recovery/DriveRecovery/UpdateExperience.h"
#include <cassert>
#include <initializer_list>
#include <cstdio>
int main(){
 using namespace SdExperience;
 for(auto s:{"3.0.0","v3.0.0","3.0.1","3.10.0","4.0.0","10.1.2"})assert(supported(s));
 for(auto s:{"2.9.99","v2.1.0","1.0.20","3","3.0","3.0.0-beta","3.0.0+build","03.0.0","3.00.0","3.0.0/evil","latest","v999999.0.0",""})assert(!supported(s));
 assert(!supported(nullptr));assert(same("v3.0.0","3.0.0"));assert(!same("3.0.0","3.0.1"));
 constexpr unsigned fw=1391216,ui=15866692;
 auto system=estimate({true,false},fw,ui,fw,262144);
 auto screen=estimate({false,true},fw,ui,ui,262144);
 auto both=estimate({true,true},fw,ui,fw+ui,262144);
 auto cached=estimate({true,true},fw,ui,0,262144);
 auto none=estimate({false,false},fw,ui,0,262144);
 assert(system.screen==0&&system.system>0&&system.total<120);
 assert(screen.system==0&&screen.screen>=ui*10ULL/115200);
 assert(both.system==system.system&&both.screen==screen.screen);
 assert(both.total>system.total&&both.total>screen.total&&both.total>cached.total);
 assert(both.total==both.system+both.screen+both.download+both.verification+10);
 assert(none.total==0&&none.download==0);
 assert(estimate({true,true},fw,ui,fw+ui,4096).total>both.total);
 printf("Version gate + automatic ETA: passed. System=%us; screen=%us; both=%us\n",system.total,screen.total,both.total);
}
