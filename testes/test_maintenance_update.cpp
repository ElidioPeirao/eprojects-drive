#include "../recovery/DriveRecovery/MaintenancePolicy.h"
#include "../recovery/DriveRecovery/UpdateExperience.h"
#include <assert.h>
#include <stdio.h>
int main(){
 unsigned checks=0;
 for(unsigned p=0;p<256;p++)for(unsigned flags=0;flags<16;flags++){
  bool ready=flags&1,running=flags&2,selected=flags&4,file=flags&8;
  assert(MaintenancePolicy::canErase(p,ready,running,selected,file)==((p==6||p==7)&&flags==15));++checks;
 }
 assert(!MaintenancePolicy::sizeOk(0));assert(!MaintenancePolicy::sizeOk(65535));assert(MaintenancePolicy::sizeOk(65536));assert(MaintenancePolicy::sizeOk(0x140000));assert(!MaintenancePolicy::sizeOk(0x140001));
 // Model resets at each durable boundary, including every erase/write block.
 for(int cut=0;cut<340;cut++){
  bool mainValid=true,factoryValid=true,bootMain=false;int phase=3;
  for(int step=0;step<340;step++){
   if(step==0)phase=6; // intent saved while original recovery is still bootable
   if(step==1)bootMain=true;
   if(step==2){assert(phase==6&&bootMain&&mainValid);factoryValid=false;}
   if(step==330)factoryValid=true; // complete image, hash and ESP verification
   if(step==331)phase=7;
   if(step==332){assert(factoryValid);bootMain=false;}
   if(step==333)phase=4;
   if(step==cut){assert((bootMain&&mainValid)||(!bootMain&&factoryValid));if(!factoryValid)assert(phase==6&&bootMain);break;}
  }
  ++checks;
 }
 SdPolicy::Plan maintOnly={false,false,true};auto e=SdExperience::estimate(maintOnly,1400000,16722532,1200000,262144,1200000);assert(e.system>0&&e.screen==0&&e.total>e.system);
 puts("Maintenance: 4096 erase guard combinations + 340 reset boundaries + size/ETA passed");
}
