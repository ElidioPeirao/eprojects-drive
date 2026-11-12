#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>
namespace DriveRec {
static constexpr uint32_t INTERVAL=2500,SESSION_MS=1800000,RETAIN_MS=43200000;
static constexpr unsigned CHANNELS=12,MAX_SESSIONS=64,HEADER_SIZE=128,RECORD_SIZE=44,MAX_RECORDS=720;
static constexpr uint32_t RESERVE=65536,MAX_BYTES=832*1024;
enum Reason:uint16_t{MANUAL=1,LIMIT=2,POWER_LOSS=3,SOURCE_CHANGE=4,UPDATE=5,STORAGE_ERROR=6};
struct Schedule{bool armed=false;uint32_t start=0,next=0;void arm(uint32_t now){armed=true;start=next=now;}unsigned due(uint32_t now){if(!armed)return 0;if(now-start>=SESSION_MS){armed=false;return 2;}if((int32_t)(now-next)<0)return 0;next+=INTERVAL;if((int32_t)(now-next)>=0)next=now+INTERVAL;return 1;}};
inline uint16_t u16(const uint8_t*p){return p[0]|(uint16_t)p[1]<<8;}
inline uint32_t u32(const uint8_t*p){return p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
inline void put16(uint8_t*p,uint16_t v){p[0]=v;p[1]=v>>8;}
inline void put32(uint8_t*p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=v>>(8*i);}
inline uint16_t crc(const uint8_t*p,unsigned n){uint16_t c=0xffff;while(n--){c^=(uint16_t)*p++<<8;for(unsigned i=0;i<8;i++)c=c&0x8000?(c<<1)^0x1021:c<<1;}return c;}
struct Header{uint32_t id=0,unixTime=0,mask=0;uint8_t count=0,simulated=0,ids[CHANNELS]={};char profile[25]={},peer[33]={};};
struct Record{uint16_t elapsed100=0,valid=0,fresh=0;int32_t values[CHANNELS]={};};
struct Summary{Header header;uint32_t duration=0;uint16_t samples=0,reason=POWER_LOSS;bool active=false;};
inline void encodeHeader(const Header&h,uint8_t*out){memset(out,0,HEADER_SIZE);memcpy(out,"DRVREC01",8);put16(out+8,1);put16(out+10,HEADER_SIZE);put32(out+12,h.id);put32(out+16,h.unixTime);put16(out+20,INTERVAL);out[22]=h.count;out[23]=h.simulated;memcpy(out+24,h.ids,12);put32(out+36,h.mask);memcpy(out+40,h.profile,24);memcpy(out+64,h.peer,32);put16(out+126,crc(out,126));}
inline bool decodeHeader(const uint8_t*b,Header&h){if(memcmp(b,"DRVREC01",8)||u16(b+8)!=1||u16(b+10)!=HEADER_SIZE||u16(b+20)!=INTERVAL||crc(b,126)!=u16(b+126)||b[22]<1||b[22]>CHANNELS||b[23]>1)return false;h={};h.id=u32(b+12);h.unixTime=u32(b+16);h.count=b[22];h.simulated=b[23];h.mask=u32(b+36);uint32_t used=0;for(unsigned i=0;i<h.count;i++){h.ids[i]=b[24+i];if(h.ids[i]>=31||used&(1UL<<h.ids[i]))return false;used|=1UL<<h.ids[i];}memcpy(h.profile,b+40,24);memcpy(h.peer,b+64,32);return h.id&&h.mask==used;}
inline bool encodeRecord(const Record&r,uint8_t*b){if(r.elapsed100>SESSION_MS/100||(r.valid|r.fresh)&0xf000||r.fresh&~r.valid)return false;memset(b,0,RECORD_SIZE);put16(b,r.elapsed100);put16(b+2,r.valid);put16(b+4,r.fresh);for(unsigned i=0;i<CHANNELS;i++){if(r.values[i]<-8388608||r.values[i]>8388607)return false;uint32_t v=(uint32_t)r.values[i];b[6+i*3]=v;b[7+i*3]=v>>8;b[8+i*3]=v>>16;}put16(b+42,crc(b,42));return true;}
inline bool decodeRecord(const uint8_t*b,Record&r){if(u16(b)>SESSION_MS/100||crc(b,42)!=u16(b+42))return false;r={};r.elapsed100=u16(b);r.valid=u16(b+2);r.fresh=u16(b+4);if((r.valid|r.fresh)&0xf000||r.fresh&~r.valid)return false;for(unsigned i=0;i<CHANNELS;i++){uint32_t v=b[6+i*3]|(uint32_t)b[7+i*3]<<8|(uint32_t)b[8+i*3]<<16;r.values[i]=(v&0x800000)?(int32_t)(v|0xff000000):(int32_t)v;}return true;}
inline void encodeFooter(uint32_t duration,uint16_t samples,Reason reason,uint8_t*b){memset(b,0,RECORD_SIZE);put16(b,0xffff);put16(b+2,reason);put32(b+6,duration);put16(b+10,samples);put16(b+42,crc(b,42));}
inline bool footer(const uint8_t*b,uint16_t samples,uint32_t&duration,uint16_t&reason){if(u16(b)!=0xffff||crc(b,42)!=u16(b+42)||u16(b+10)!=samples||u32(b+6)>SESSION_MS||u16(b+2)<1||u16(b+2)>STORAGE_ERROR)return false;duration=u32(b+6);reason=u16(b+2);return true;}
inline uint32_t recordDuration(const Record&r){uint32_t n=(uint32_t)r.elapsed100*100+INTERVAL;return n>SESSION_MS?SESSION_MS:n;}
}
