#pragma once
#include <stdint.h>
namespace SdClockPolicy {inline uint32_t validated(uint32_t value){return value==1000000?1000000:4000000;}}
