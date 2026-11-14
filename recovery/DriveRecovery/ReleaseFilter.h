#pragma once
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include "ArduinoJson-v7.4.3.h"
namespace ReleaseFilter {
// A hard heap ceiling for both the filter and selected release fields.
class Budget:public ArduinoJson::Allocator {
 struct alignas(std::max_align_t) Header{size_t bytes;};
 size_t ceiling;
 public:size_t used=0,peak=0;
 explicit Budget(size_t limit=32768):ceiling(limit){}
 void*allocate(size_t bytes)override{if(used>ceiling||sizeof(Header)>ceiling-used||bytes>ceiling-used-sizeof(Header))return nullptr;auto*h=static_cast<Header*>(std::malloc(sizeof(Header)+bytes));if(!h)return nullptr;h->bytes=bytes+sizeof(Header);used+=h->bytes;if(used>peak)peak=used;return h+1;}
 void deallocate(void*p)override{if(!p)return;auto*h=static_cast<Header*>(p)-1;used-=h->bytes;std::free(h);}
 void*reallocate(void*p,size_t bytes)override{if(!p)return allocate(bytes);if(!bytes){deallocate(p);return nullptr;}auto*h=static_cast<Header*>(p)-1;size_t old=h->bytes-sizeof(Header);if(old>=bytes)return p;void*next=allocate(bytes);if(next){std::memcpy(next,p,old);deallocate(p);}return next;}
};
enum Result{Ok,Invalid,Incomplete,NoMemory,WrongRoot,TooMany};
inline Result compact(ArduinoJson::JsonVariant value){
 if(!value.is<ArduinoJson::JsonObject>())return Invalid;auto row=value.as<ArduinoJson::JsonObject>();
 if(!row["tag_name"].is<const char*>()||!row["draft"].is<bool>()||!row["prerelease"].is<bool>()||!row["assets"].is<ArduinoJson::JsonArray>())return Invalid;
 for(auto asset:row["assets"].as<ArduinoJson::JsonArray>()){
  const char*name=asset["name"]|"";const char*url=asset["url"]|"";
  if(!std::strcmp(name,"drive-ota.json")){row["manifest"]=url;if(asset["digest"].is<const char*>())row["manifestSha"]=asset["digest"];if(asset["size"].is<uint32_t>())row["manifestSize"]=asset["size"];break;}
 }
 row.remove("assets");return Ok;
}
template<class Reader>Result parse(Reader&reader,ArduinoJson::JsonDocument&doc,Budget&budget,bool single=false){
 ArduinoJson::JsonDocument filter(&budget);
 auto fields=single?filter.to<ArduinoJson::JsonObject>():filter[0].to<ArduinoJson::JsonObject>();
 fields["tag_name"]=true;fields["draft"]=true;fields["prerelease"]=true;fields["assets"][0]["name"]=true;fields["assets"][0]["url"]=true;fields["assets"][0]["digest"]=true;fields["assets"][0]["size"]=true;
 if(filter.overflowed())return NoMemory;
 auto error=ArduinoJson::deserializeJson(doc,reader,ArduinoJson::DeserializationOption::Filter(filter),ArduinoJson::DeserializationOption::NestingLimit(16));
 if(error==ArduinoJson::DeserializationError::NoMemory)return NoMemory;
 if(error==ArduinoJson::DeserializationError::IncompleteInput||error==ArduinoJson::DeserializationError::EmptyInput)return Incomplete;
 if(error)return Invalid;
 if(single){if(!doc.is<ArduinoJson::JsonObject>())return WrongRoot;auto result=compact(doc.as<ArduinoJson::JsonVariant>());if(result!=Ok)return result;}
 else{if(!doc.is<ArduinoJson::JsonArray>())return WrongRoot;if(doc.size()>5)return TooMany;for(ArduinoJson::JsonVariant value:doc.as<ArduinoJson::JsonArray>()){auto result=compact(value);if(result!=Ok)return result;}}
 return doc.overflowed()?NoMemory:Ok;
}
}
