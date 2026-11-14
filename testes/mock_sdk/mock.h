#pragma once
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <stdint.h>
#include <stdio.h>
#include <cstring>
#include <assert.h>
using std::min;
struct String:std::string {using std::string::string;String(const std::string&s):std::string(s){}String(uint64_t n):std::string(std::to_string(n)){}unsigned length()const{return size();}};
struct HardwareSerial{void print(const String&){}void write(int){}void println(const char*){}void flush(){}};inline HardwareSerial Serial;
struct Restart{};struct Cut{};
inline int cutAt=-1,operations=0,erasures=0;inline bool card=true,badReadback=false;
inline void durable(){if(operations++==cutAt)throw Cut();}
struct ESPClass {void restart(){throw Restart();}};inline ESPClass ESP;
inline void delay(unsigned){}
using esp_err_t=int;constexpr int ESP_OK=0,ESP_PARTITION_TYPE_APP=0,ESP_PARTITION_SUBTYPE_APP_FACTORY=0,ESP_IMAGE_VERIFY=0;
struct esp_partition_t {uint32_t address,size;};
inline esp_partition_t mainPart={0x150000,0x1c0000},factory={0x10000,0x140000};
inline const esp_partition_t*running=&mainPart;inline const esp_partition_t*selected=&mainPart;
inline std::vector<uint8_t> payload,flash;
inline const esp_partition_t*esp_ota_get_running_partition(){return running;}
inline const esp_partition_t*esp_partition_find_first(int,int,const char*){return &factory;}
inline const esp_partition_t*esp_ota_get_boot_partition(){return selected;}
inline int esp_ota_set_boot_partition(const esp_partition_t*p){selected=p;durable();return 0;}
inline int esp_partition_read(const esp_partition_t*,uint32_t at,void*b,size_t n){if(at+n>flash.size())return -1;memcpy(b,flash.data()+at,n);return 0;}
inline int esp_partition_erase_range(const esp_partition_t*p,uint32_t at,uint32_t n){assert(p==&factory&&running==&mainPart&&selected==&mainPart);assert(at+n<=factory.size);std::fill(flash.begin()+at,flash.begin()+at+n,255);++erasures;durable();return 0;}
inline int esp_partition_write(const esp_partition_t*p,uint32_t at,const void*b,size_t n){assert(p==&factory&&selected==&mainPart);memcpy(flash.data()+at,b,n);if(badReadback&&at==0)flash[100]^=1;durable();return 0;}
struct esp_partition_pos_t {uint32_t offset,size;};struct esp_image_metadata_t{};
inline int esp_image_verify(int,const esp_partition_pos_t*,esp_image_metadata_t*){return flash[0]==0xe9?0:-1;}
struct File {bool good=true;size_t at=0;operator bool()const{return good;}size_t size()const{return payload.size();}size_t read(uint8_t*b,size_t n){n=min(n,payload.size()-at);memcpy(b,payload.data()+at,n);at+=n;return n;}void close(){}};
inline unsigned sdFrequency=0;struct SDClass{template<class T>bool begin(int,T&,int frequency){sdFrequency=frequency;return card;}File open(const char*){File f;f.good=card;return f;}};inline SDClass SD;
struct SPIClass{void begin(int,int,int,int){}};inline SPIClass SPI;
inline std::map<std::string,uint32_t> nums;inline std::map<std::string,String> texts;
struct Preferences {bool begin(const char*,bool){return true;}void end(){}unsigned getUChar(const char*k,unsigned def){return nums.count(k)?nums[k]:def;}uint32_t getUInt(const char*k,uint32_t def){return nums.count(k)?nums[k]:def;}bool getBool(const char*k,bool def){return nums.count(k)?nums[k]:def;}String getString(const char*k,const char*def){return texts.count(k)?texts[k]:String(def);}unsigned putUChar(const char*k,unsigned n){nums[k]=n;durable();return 1;}};
// Deterministic stand-in only for driver fault injection; real builds use mbedTLS SHA-256.
struct mbedtls_sha256_context{uint32_t crc=2166136261U;};
inline void mbedtls_sha256_init(mbedtls_sha256_context*c){c->crc=2166136261U;}inline void mbedtls_sha256_starts(mbedtls_sha256_context*c,int){c->crc=2166136261U;}inline void mbedtls_sha256_update(mbedtls_sha256_context*c,const uint8_t*b,size_t n){for(size_t i=0;i<n;i++)c->crc=(c->crc^b[i])*16777619U;}inline void mbedtls_sha256_finish(mbedtls_sha256_context*c,uint8_t*b){for(int i=0;i<32;i++)b[i]=(c->crc>>((i%4)*8))&255;}inline void mbedtls_sha256_free(mbedtls_sha256_context*){}
inline String digest(const std::vector<uint8_t>&v){mbedtls_sha256_context c;mbedtls_sha256_init(&c);mbedtls_sha256_update(&c,v.data(),v.size());uint8_t b[32];mbedtls_sha256_finish(&c,b);char hex[65];for(int i=0;i<32;i++)sprintf(hex+i*2,"%02x",b[i]);hex[64]=0;return hex;}
