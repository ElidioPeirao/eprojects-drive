#pragma once
#include <stdint.h>
#define SHIFT_LED_COUNT 6U
#define SHIFT_MAX_RPM 6000U
#define SHIFT_HYSTERESIS_RPM 80U
static unsigned shiftLevel(unsigned previous,int32_t rpm,int valid){
 if(!valid||rpm<0)return 0;
 if(previous>SHIFT_LED_COUNT)previous=0;
 while(previous<SHIFT_LED_COUNT&&(uint32_t)rpm>=(previous+1)*1000U)++previous;
 while(previous&&(uint32_t)rpm<previous*1000U-SHIFT_HYSTERESIS_RPM)--previous;
 return previous;
}
static unsigned shiftMask(unsigned level){return level>=SHIFT_LED_COUNT?63U:(1U<<level)-1U;}

static unsigned shiftLevelFor(unsigned previous,int32_t rpm,int valid,unsigned maximum){
 if(maximum<2000||maximum>12000)maximum=SHIFT_MAX_RPM;
 if(!valid||rpm<0)return 0;if(previous>SHIFT_LED_COUNT)previous=0;
 while(previous<SHIFT_LED_COUNT&&(uint32_t)rpm>=(previous+1)*maximum/SHIFT_LED_COUNT)++previous;
 while(previous&&(uint32_t)rpm<previous*maximum/SHIFT_LED_COUNT-SHIFT_HYSTERESIS_RPM)--previous;
 return previous;
}
