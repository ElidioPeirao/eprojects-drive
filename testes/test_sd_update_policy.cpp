#include "../recovery/DriveRecovery/UpdatePolicy.h"
#include <assert.h>
#include <string>
#include <stdio.h>
int main(){
 using namespace SdPolicy;
 std::string hash(64,'a');assert(hashText(hash.c_str()));assert(!hashText(nullptr));assert(!hashText(""));
 for(unsigned n=0;n<130;n++)if(n!=64)assert(!hashText(std::string(n,'a').c_str()));
 for(unsigned i=0;i<64;i++){std::string damaged=hash;damaged[i]='g';assert(!hashText(damaged.c_str()));}
 assert(assetName("firmware-2.1.0.bin"));assert(!assetName("../firmware.bin"));assert(!assetName("/firmware.bin"));assert(!assetName("a\\b.bin"));assert(!assetName("a?b.bin"));
 assert(sizeAllowed(1390208,15864176));assert(!sizeAllowed(0x1c0001,15864176));assert(!sizeAllowed(1390208,16777217));assert(!sizeAllowed(0,15864176));
 // Exiting after the display was touched would mix the old panel and new UI.
 assert(!canExit(InstallingHmi));assert(!canExit(InstallingEsp));assert(canExit(Idle));assert(canExit(Downloaded));assert(canExit(Complete));assert(canExit(Downloading));
 assert(knownPhase(6)&&knownPhase(7));assert(!canExit(InstallingMaintenance)&&!canExit(MaintenanceWritten));
 for(unsigned i=8;i<256;i++){assert(!knownPhase(i));assert(!canExit((Phase)i));}
 assert(sizeAllowed(1400000,15429668));assert(sizeAllowed(1400000,16000000));assert(!sizeAllowed(1400000,16000001));assert(!sizeAllowed(1400000,16723576));
 // Same UI + different firmware must never download/flash the Nextion.
 auto fwOnly=choose(false,true,2100,142362081,2100,142362081,false);assert(fwOnly.firmware&&!fwOnly.hmi);
 auto uiOnly=choose(true,true,2000,142362080,2100,142362081,false);assert(!uiOnly.firmware&&uiOnly.hmi);
 auto both=choose(false,true,2000,142362080,2100,142362081,false);assert(both.firmware&&both.hmi);
 auto current=choose(true,true,2100,142362081,2100,142362081,false);assert(!current.firmware&&!current.hmi);
 auto unknown=choose(true,false,0,0,2100,142362081,false);assert(!unknown.firmware&&unknown.hmi);
 auto changed=choose(true,true,2100,142362081,2100,142362081,true);assert(!changed.firmware&&changed.hmi);
 auto incompatible=choose(true,true,2100,99,2100,142362081,false);assert(incompatible.hmi);
 puts("SD update policy: validation and interrupted-installation guards passed");
}
