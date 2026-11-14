#pragma once
#include <stdint.h>
namespace MaintenancePolicy {
constexpr uint8_t Pending=6, Written=7;
constexpr uint32_t Address=0x10000, Capacity=0x140000, MainAddress=0x150000;
inline bool pending(uint8_t p){return p==Pending||p==Written;}
inline bool sizeOk(uint32_t n){return n>=65536&&n<=Capacity;}
inline bool canErase(uint8_t phase,bool ready,bool correctRunning,bool mainSelected,bool fileValid){return pending(phase)&&ready&&correctRunning&&mainSelected&&fileValid;}
}
