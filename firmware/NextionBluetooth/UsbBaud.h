#pragma once
#include <Arduino.h>
#include "soc/uart_struct.h"
#include "esp32-hal-cpu.h"
// ESP32 original: mede pulsos sem destruir/recriar UART0 nem seu buffer RX.
namespace NxUsbBaud {
inline void arm(){UART0.auto_baud.en=0;UART0.auto_baud.glitch_filt=8;UART0.auto_baud.en=1;}
inline void stop(){UART0.auto_baud.en=0;}
inline uint32_t edges(){return UART0.rxd_cnt.edge_cnt;}
inline uint32_t read(){
 if(edges()<30)return 0;
 uint32_t divisor=(UART0.lowpulse.min_cnt+UART0.highpulse.min_cnt)>>1;
 if(!divisor)return 0;
 uint32_t raw=getApbFrequency()/divisor,best=0,error=UINT32_MAX;
 const uint32_t rates[]={2400,4800,9600,19200,38400,57600,115200};
 for(auto rate:rates){uint32_t delta=raw>rate?raw-rate:rate-raw;if(delta<error){best=rate;error=delta;}}
 return error<=best/5?best:0;
}
}
