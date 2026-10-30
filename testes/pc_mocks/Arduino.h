#pragma once
#include <stdint.h>
#include <cstring>
#include <cstdio>
#include <algorithm>
using std::min;
using portMUX_TYPE=int;
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(x) ((void)0)
#define portEXIT_CRITICAL(x) ((void)0)
uint32_t millis();
