#include <cassert>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include "../recovery/DriveRecovery/SdClockPolicy.h"
int main(){
 assert(SdClockPolicy::validated(400000)==400000);
 for(uint32_t value:{0u,1u,399999u,400001u,1000000u,4000000u,8000000u,0xffffffffu})assert(SdClockPolicy::validated(value)==1000000);
 assert(SdClockPolicy::Minimum<SdClockPolicy::Default);
 puts("SD policy: legacy 4 MHz and invalid settings migrate to 1 MHz; verified 400 kHz setting preserved; bounded lower retry clock.");
}
