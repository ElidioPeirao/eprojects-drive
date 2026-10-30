#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <atomic>
namespace PcLink {
extern std::atomic<bool> active;
struct Sample {uint32_t at;int32_t value;uint8_t id,valid,simulated;};
struct SampleQueue {
 static constexpr unsigned CAPACITY=256;
 Sample entries[CAPACITY]={};unsigned head=0,count=0;uint32_t dropped=0;
 void clear(){head=count=0;dropped=0;}
 void push(Sample s){if(count==CAPACITY){head=(head+1)%CAPACITY;--count;++dropped;}entries[(head+count)%CAPACITY]=s;++count;}
 const Sample &peek(unsigned i)const{return entries[(head+i)%CAPACITY];}
 void pop(unsigned n){if(n>count)n=count;head=(head+n)%CAPACITY;count-=n;}
};
struct Packet {
 static constexpr unsigned CAPACITY=640;
 char data[CAPACITY];unsigned used=0;bool good=true;
 Packet(){data[0]=0;}
 void put(const char*s){unsigned n=strlen(s);if(used+n>=CAPACITY){good=false;return;}memcpy(data+used,s,n+1);used+=n;}
 void fmt(const char*f,...){if(!good)return;va_list a;va_start(a,f);int n=vsnprintf(data+used,CAPACITY-used,f,a);va_end(a);if(n<0||(unsigned)n>=CAPACITY-used){good=false;return;}used+=(unsigned)n;}
 void json(const char*s){put("\"");for(unsigned n=0;s&&s[n]&&n<255;++n){unsigned char c=s[n];if(c=='"')put("\\\"");else if(c=='\\')put("\\\\");else if(c=='\n')put("\\n");else if(c=='\r')put("\\r");else if(c=='\t')put("\\t");else if(c<32)fmt("\\u%04x",c);else{char v[2]={(char)c,0};put(v);}}put("\"");}
};
struct Budget {
 uint32_t at=0,tokens=1200;
 void refill(uint32_t now){uint32_t elapsed=now-at;at=now;if(elapsed>1000)elapsed=1000;uint32_t add=elapsed*9;tokens=tokens+add>1800?1800:tokens+add;}
 bool take(unsigned n){if(n>tokens)return false;tokens-=n;return true;}
};
}
