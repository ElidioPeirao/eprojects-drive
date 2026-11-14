#include <string>
#include <cstring>
#include <cassert>
#include <stdio.h>
#include <algorithm>
#include <iostream>
#include "../recovery/DriveRecovery/ReleaseFilter.h"
using std::min;
struct Request{size_t limit=524288;bool cancel=false;};bool stopped(Request&r){return r.cancel;}
void vTaskDelay(unsigned){}
class Http{std::string raw;size_t at=0,chunk;bool broken;public:Http(std::string s,size_t c=1024,bool b=false):raw(s),chunk(c),broken(b){}int read(char*out,size_t n){if(broken&&at>=raw.size()/2)return -1;size_t take=std::min({n,chunk,raw.size()-at});if(broken)take=std::min(take,raw.size()/2-at);std::memcpy(out,raw.data()+at,take);at+=take;return (int)take;}bool complete(){return at==raw.size()&&!broken;}};
class HttpJsonReader {
 Http&http;Request&request;char buffer[1024];int at=0,count=0;
 public:size_t received=0;bool failed=false,excess=false;
 HttpJsonReader(Http&h,Request&r):http(h),request(r){}
 int read(){if(at==count){if(stopped(request)){failed=true;return -1;}if(received>=request.limit){char extra;int n=http.read(&extra,1);excess=n>0;failed=n<0;return -1;}count=http.read(buffer,min(sizeof(buffer),request.limit-received));at=0;if(count<=0){failed=count<0;return -1;}received+=count;vTaskDelay(1);}return (unsigned char)buffer[at++];}
 size_t readBytes(char*out,size_t size){size_t n=0;while(n<size){int c=read();if(c<0)break;out[n++]=(char)c;}return n;}
 bool finish(){int c;while((c=read())>=0)if(c!=' '&&c!='\r'&&c!='\n'&&c!='\t')return false;return !failed&&!excess&&http.complete();}
};
std::string fixture(){std::string raw="[";for(int i=0;i<5;i++){if(i)raw+=",";raw+="{\"tag_name\":\"v3.1."+std::to_string(i)+"\",\"draft\":false,\"prerelease\":false,\"body\":\""+std::string(16000,'x')+"\",\"author\":{\"metadata\":\""+std::string(6000,'z')+"\"},\"assets\":[";for(int a=0;a<6;a++){if(a)raw+=",";raw+="{\"name\":\""+std::string(a==5?"driv\\u0065-ota.json":"firmware.bin")+"\",\"url\":\"https://api.github.com/repos/ElidioPeirao/eprojects-drive/releases/assets/"+std::to_string(i*10+a)+"\",\"body\":\""+std::string(1000,'y')+"\"}";}raw+="]}";}return raw+"]";}
size_t evaluate(const std::string&raw,size_t chunk=1024,bool requireManifest=true){Http h(raw,chunk);Request r;HttpJsonReader reader(h,r);ReleaseFilter::Budget budget;size_t size=0;{ArduinoJson::JsonDocument doc(&budget);assert(ReleaseFilter::parse(reader,doc,budget)==ReleaseFilter::Ok);assert(reader.finish());assert(doc.size()==5);for(auto row:doc.as<ArduinoJson::JsonArray>()){assert(row["tag_name"].is<const char*>()&&(!requireManifest||row["manifest"].is<const char*>()));assert(row["assets"].isNull()&&row["body"].isNull()&&row["author"].isNull());}std::string output;size=ArduinoJson::serializeJson(doc,output);assert(size==output.size()&&size<2000);assert(budget.peak<=32768);printf("Filtered stream: input=%zu output=%zu parserPeak=%zu chunk=%zu\n",raw.size(),size,budget.peak,chunk);}assert(budget.used==0);return size;}
int main(int argc,char**){
 if(argc>1){std::string input((std::istreambuf_iterator<char>(std::cin)),{});evaluate(input,1024,false);return 0;}
 auto raw=fixture();for(size_t chunk:{size_t(1),size_t(7),size_t(1024)})evaluate(raw,chunk);
 {Http h(raw);Request r;HttpJsonReader input(h,r);ReleaseFilter::Budget budget(1024);ArduinoJson::JsonDocument doc(&budget);assert(ReleaseFilter::parse(input,doc,budget)==ReleaseFilter::NoMemory);}
 {Http h(raw,1024,true);Request r;HttpJsonReader input(h,r);ReleaseFilter::Budget budget;ArduinoJson::JsonDocument doc(&budget);assert(ReleaseFilter::parse(input,doc,budget)!=ReleaseFilter::Ok);assert(input.failed);}
 {Http h(raw);Request r;r.limit=4096;HttpJsonReader input(h,r);ReleaseFilter::Budget budget;ArduinoJson::JsonDocument doc(&budget);assert(ReleaseFilter::parse(input,doc,budget)!=ReleaseFilter::Ok);assert(input.excess);}
 {Http h(raw);Request r;r.cancel=true;HttpJsonReader input(h,r);ReleaseFilter::Budget budget;ArduinoJson::JsonDocument doc(&budget);assert(ReleaseFilter::parse(input,doc,budget)!=ReleaseFilter::Ok);assert(input.failed);}
 for(const auto&bad:{std::string("{}"),std::string("[{\"tag_name\":7,\"draft\":false,\"prerelease\":false,\"assets\":[]}]"),std::string("[null]"),std::string("[[[[[[[[[[[[[[[[[[[]]]]]]]]]]]]]]]]]]]")}){Http h(bad);Request r;HttpJsonReader input(h,r);ReleaseFilter::Budget budget;ArduinoJson::JsonDocument doc(&budget);assert(ReleaseFilter::parse(input,doc,budget)!=ReleaseFilter::Ok);}
 {Http h("[] garbage");Request r;HttpJsonReader input(h,r);ReleaseFilter::Budget budget;ArduinoJson::JsonDocument doc(&budget);assert(ReleaseFilter::parse(input,doc,budget)==ReleaseFilter::Ok&&!input.finish());}
 {Http h("[] \r\n\t");Request r;HttpJsonReader input(h,r);ReleaseFilter::Budget budget;ArduinoJson::JsonDocument doc(&budget);assert(ReleaseFilter::parse(input,doc,budget)==ReleaseFilter::Ok&&input.finish());}
 puts("Actual filtered release parser and HTTP reader: bounded heap, large ignored fields, Unicode escapes, small chunks, missing bytes, trailing garbage, OOM, wrong schema, oversized input, depth and cancellation passed.");
}
