#pragma once
#include <stdint.h>
typedef struct {uint32_t began;uint8_t active,painted;} BootReconnect;
static void reconnectBegin(BootReconnect *s,uint32_t now,int saved){s->began=now;s->active=!!saved;s->painted=0;}
static int reconnectExpired(const BootReconnect *s,uint32_t now){return s->active&&(uint32_t)(now-s->began)>=5000U;}
