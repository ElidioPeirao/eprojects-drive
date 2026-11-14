#include "../recovery/DriveRecovery/ClockPolicy.h"
#include "../recovery/DriveRecovery/BuildClock.h"
#include <assert.h>
#include <initializer_list>
#include <stdlib.h>
#include <stdio.h>
int main(){
 _putenv("TZ=UTC");_tzset();uint32_t b=BUILD_UTC_EPOCH;
 assert(!ClockPolicy::usable(0,b));assert(ClockPolicy::seed(b,0)==b);assert(ClockPolicy::seed(b,b-1000)==b);assert(ClockPolicy::seed(b,b+1000)==b+1000);assert(ClockPolicy::seed(b,0xffffffff)==b);assert(ClockPolicy::seed(0,0)==0);
 uint32_t out=0;assert(ClockPolicy::serverDate("Fri, 13 Nov 2026 01:47:24 GMT",b,out));assert(out==1794534444);
 for(const char*s:{"", "Fri, 31 Feb 2026 01:00:00 GMT", "Fri, 13 Nov 2026 25:00:00 GMT", "Fri, 13 Nov 2026 01:00:00 UTC", "Fri, 13 Nov 2026 01:00:00 GMT junk", "Fri, 13 Nov 1970 01:00:00 GMT", "Fri, 13 Nov 2099 01:00:00 GMT"})assert(!ClockPolicy::serverDate(s,b,out));
 puts("Clock: offline seed, saved UTC, invalid/future values and verified-server Date parsing passed.");
}
