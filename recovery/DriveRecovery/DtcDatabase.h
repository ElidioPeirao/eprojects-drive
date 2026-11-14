#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
namespace DtcDb {
constexpr unsigned HeaderSize=80,IndexSize=16,MaxText=320,MaxRecord=10+2*MaxText;
enum Status:uint8_t{Found,NotFound,Corrupt,IoError,Unavailable,Pending};
inline uint16_t u16(const uint8_t*p){return p[0]|uint16_t(p[1])<<8;}
inline uint32_t u32(const uint8_t*p){return p[0]|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;}
inline uint32_t crc32(const uint8_t*p,size_t n){uint32_t c=~0U;while(n--){c^=*p++;for(unsigned b=0;b<8;b++)c=(c>>1)^(0xedb88320U&uint32_t(-int32_t(c&1)));}return ~c;}
struct Result{char text[MaxText+1]={};uint16_t scope=0;uint8_t source=0;bool portuguese=false;Status status=Pending;};
struct Access{virtual uint32_t size()=0;virtual bool read(uint32_t,void*,size_t)=0;virtual ~Access()=default;};
class Database{
 Access&io;uint32_t length=0,count=0,dataAt=0;uint16_t scopes=0;bool valid=false;uint8_t payload[MaxRecord];
 Status exact(uint16_t code,uint16_t scope,bool english,Result&out){
  uint32_t target=uint32_t(scope)<<16|code,lo=0,hi=count;uint8_t entry[IndexSize];
  while(lo<hi){uint32_t mid=lo+(hi-lo)/2;if(!io.read(HeaderSize+mid*IndexSize,entry,sizeof entry))return IoError;uint32_t key=uint32_t(u16(entry+2))<<16|u16(entry);if(key<target)lo=mid+1;else hi=mid;}
  if(lo==count)return NotFound;if(!io.read(HeaderSize+lo*IndexSize,entry,sizeof entry))return IoError;
  if(u16(entry)!=code||u16(entry+2)!=scope)return NotFound;
  uint32_t at=u32(entry+4);unsigned size=u16(entry+8);if(size<10||size>MaxRecord||at<dataAt||at>length||size>length-at)return Corrupt;
  if(!io.read(at,payload,size))return IoError;if(crc32(payload,size)!=u32(entry+12)||u16(payload)!=code||u16(payload+2)!=scope||payload[4]!=entry[10]||payload[5]!=entry[11])return Corrupt;
  unsigned en=u16(payload+6),pt=u16(payload+8);if(en>MaxText||pt>MaxText||size!=10+en+pt||!en||entry[11]<1||entry[11]>3||entry[10]>1||bool(pt)!=bool(entry[10]&1))return Corrupt;
  for(unsigned i=10;i<size;i++)if(payload[i]<32||payload[i]>126)return Corrupt;
  bool translated=pt&&!english;unsigned n=translated?pt:en;memcpy(out.text,payload+10+(translated?en:0),n);out.text[n]=0;out.scope=scope;out.source=entry[11];out.portuguese=translated;return Found;
 }
 public:explicit Database(Access&a):io(a){}
 bool open(uint32_t catalog){uint8_t h[HeaderSize];valid=false;if(io.size()<HeaderSize||!io.read(0,h,sizeof h)||memcmp(h,"DRVDTC01",8)||u16(h+8)!=1||u16(h+10)!=HeaderSize||crc32(h,76)!=u32(h+76))return false;
  length=u32(h+12);count=u32(h+16);scopes=u16(h+20);dataAt=u32(h+28);
  if(length!=io.size()||length>8U*1024*1024||!count||count>100000||!scopes||scopes>1024||u16(h+22)!=IndexSize||u32(h+24)!=HeaderSize||dataAt!=HeaderSize+count*IndexSize||dataAt>length||u32(h+32)!=catalog)return false;
  valid=true;return true;
 }
 uint32_t rows()const{return valid?count:0;}unsigned scopeCount()const{return valid?scopes:0;}
 Status lookup(uint16_t code,uint16_t scope,bool english,Result&out){out={};if(!valid||scope>=scopes){out.status=Unavailable;return out.status;}auto s=exact(code,0,english,out);if(s==NotFound&&scope)s=exact(code,scope,english,out);out.status=s;return s;}
};
}
