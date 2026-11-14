#pragma once
#include <stdint.h>
struct NetworkGate {uint32_t ticket=0;bool busy=false;uint32_t next(){if(!++ticket)++ticket;return ticket;}uint32_t start(){busy=true;return next();}void cancel(){busy=false;next();}bool finish(uint32_t id){if(!busy||id!=ticket)return false;busy=false;return true;}bool current(uint32_t id)const{return busy&&id==ticket;}};
