#pragma once
#include <stdint.h>
namespace SdClockPolicy {
// Conservative clock for the external SPI module; migrate legacy 4 MHz settings.
inline constexpr uint32_t Default=1000000, Minimum=400000;
inline uint32_t validated(uint32_t value){return value==Minimum?Minimum:Default;}
}
