#pragma once
#include <string>
#include <vector>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <cstring>
#include <cstdint>
#include <cstdio>
#include <cassert>
#include <type_traits>
struct String:std::string{using std::string::string;using std::string::operator=;String(const std::string&s):std::string(s){}String(char c):std::string(1,c){}template<class T,typename std::enable_if<std::is_integral<T>::value&&!std::is_same<T,char>::value,int>::type=0>String(T n):std::string(std::to_string(n)){}bool startsWith(const char*s)const{return rfind(s,0)==0;}bool isEmpty()const{return empty();}int indexOf(const char*s)const{auto p=find(s);return p==npos?-1:p;}String substring(unsigned at,unsigned end=~0u)const{return at<size()?substr(at,end==~0u?npos:end-at):String("");}};
using portMUX_TYPE=std::mutex;
#define portMUX_INITIALIZER_UNLOCKED {}
#define portENTER_CRITICAL(p) (p)->lock()
#define portEXIT_CRITICAL(p) (p)->unlock()
struct Q{unsigned capacity,width;std::deque<std::vector<uint8_t>>items;};using QueueHandle_t=Q*;constexpr int pdTRUE=1;
inline QueueHandle_t xQueueCreate(unsigned n,unsigned width){return new Q{n,width,{}};}
inline int xQueueSend(Q*q,const void*p,int){if(q->items.size()>=q->capacity)return 0;q->items.emplace_back((uint8_t*)p,(uint8_t*)p+q->width);return 1;}
inline int xQueueReceive(Q*q,void*p,int){if(q->items.empty())return 0;memcpy(p,q->items.front().data(),q->width);q->items.pop_front();return 1;}
inline bool workerContext=false,cardPresent=true,readFault=false;inline std::deque<bool> mountResults;inline std::vector<unsigned> mountClocks;inline unsigned ioCalls=0,mounts=0;inline std::map<std::string,std::vector<uint8_t>>disk;inline std::map<std::string,uint32_t>prefs;inline std::map<std::string,std::string>prefStrings;
inline void io(){assert(workerContext);ioCalls++;}
struct Handle{std::string path;size_t at=0;};
struct File{std::shared_ptr<Handle>h;File(){}explicit File(std::string p):h(new Handle{p,0}){}operator bool()const{return h&&cardPresent;}size_t size(){io();return h?disk[h->path].size():0;}bool seek(uint32_t at){io();if(!h||!cardPresent||at>disk[h->path].size())return false;h->at=at;return true;}size_t read(uint8_t*p,size_t n){io();if(!h||!cardPresent||readFault)return 0;auto&b=disk[h->path];n=n<b.size()-h->at?n:b.size()-h->at;memcpy(p,b.data()+h->at,n);h->at+=n;return n;}void close(){io();h.reset();}};
constexpr int FILE_READ=0;struct SDType{bool begin(int,int&,unsigned hz,const char*path,unsigned maxFiles,bool format){io();mounts++;mountClocks.push_back(hz);assert(hz==1000000||hz==400000);assert(!strcmp(path,"/sd")&&maxFiles==1&&!format);bool ok=cardPresent;if(!mountResults.empty()){ok=ok&&mountResults.front();mountResults.pop_front();}return ok;}File open(const String&p,int){io();return cardPresent&&disk.count(p)?File(p):File();}void end(){io();}};inline SDType SD;
struct SPIType{bool begin(int,int,int,int){io();return true;}void end(){io();}operator int&(){static int x=0;return x;}};inline SPIType SPI;
struct Preferences{std::string ns;bool begin(const char*n,bool){ns=n;return true;}void end(){}uint32_t getUInt(const char*k,uint32_t def){std::string key=ns+"/"+k;return prefs.count(key)?prefs[key]:def;}String getString(const char*k,const String&def){auto key=ns+"/"+k;return prefStrings.count(key)?String(prefStrings[key]):def;}unsigned putUInt(const char*k,unsigned n){prefs[ns+"/"+k]=n;return 4;}};

struct SerialType{template<class... A>void printf(const char*,A...){}void println(const char*){}};inline SerialType Serial;struct ESPType{unsigned getFreeHeap(){return 34000;}unsigned getMaxAllocHeap(){return 18000;}};inline ESPType ESP;inline void delay(unsigned ms){assert(workerContext&&ms<=20);}
