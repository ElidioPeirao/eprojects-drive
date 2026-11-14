#pragma once
#include <stddef.h>
// The upload bridge receives 4096-byte blocks; interactive operation receives
// short PC commands and HMI touch/READY frames. Allocate for the active role.
struct SerialMemory {size_t usbRx,usbTx,hmiRx,hmiTx;};
static SerialMemory serialMemory(bool authorized,bool bridge,bool confirmation){
 bool maintenance=authorized&&(bridge||confirmation);
 return maintenance?SerialMemory{16384,4096,2048,0}:SerialMemory{2048,2048,2048,512};
}
