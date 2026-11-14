#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
// UI thread only. Complete commands are copied; no String lifetime or heap fragmentation.
struct UiCommandQueue {
 static constexpr size_t Capacity=6144,MaxPacket=256;uint8_t data[Capacity]={};size_t head=0,tail=0,used=0;
 void clear(){head=tail=used=0;}bool pending()const{return used!=0;}
 bool push(const char*text,size_t length){size_t n=length+3;if(n>MaxPacket||n+2>Capacity-used)return false;auto put=[&](uint8_t b){data[tail]=b;tail=(tail+1)%Capacity;used++;};put(n&255);put(n>>8);for(size_t i=0;i<length;i++)put((uint8_t)text[i]);put(255);put(255);put(255);return true;}
 bool front(uint8_t*out,size_t&length)const{if(used<2)return false;length=data[head]|(size_t(data[(head+1)%Capacity])<<8);if(length<3||length>MaxPacket||length+2>used)return false;for(size_t i=0;i<length;i++)out[i]=data[(head+2+i)%Capacity];return true;}
 void pop(size_t length){head=(head+2+length)%Capacity;used-=length+2;if(!used)head=tail=0;}
};
