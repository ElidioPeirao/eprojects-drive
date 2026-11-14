#include "DtcLibrary.h"
#include "SdClockPolicy.h"
#include <Arduino.h>
#include <SD.h>
#include <SPI.h>
#include <Preferences.h>
#include <atomic>
#include <freertos/queue.h>
namespace DtcLibrary {
struct Key{uint16_t code,scope;bool english;};struct Cell{Key key={};DtcDb::Result result;uint32_t ticket=0,age=0;uint8_t state=0;};
struct Request{uint8_t slot;uint32_t ticket;};
static Cell cache[8];static QueueHandle_t queue=nullptr;static portMUX_TYPE guard=portMUX_INITIALIZER_UNLOCKED;
static std::atomic<uint8_t>current{Dormant};static std::atomic<uint32_t>changes{0},context{0},rowCount{0};static std::atomic<bool>resetWanted{false},serviceFailed{false};static unsigned selected=0;static uint32_t serial=0,age=0;
struct SdAccess:DtcDb::Access{File file;uint32_t size()override{return file?file.size():0;}bool read(uint32_t at,void*p,size_t n)override{return file&&file.seek(at)&&file.read((uint8_t*)p,n)==n;}};
static SdAccess storage;static DtcDb::Database database(storage);
static void clear(){portENTER_CRITICAL(&guard);for(auto&c:cache)c.state=0;++serial;portEXIT_CRITICAL(&guard);}
static void setState(State s){current=s;++changes;++context;}
static void mount(){
 setState(Loading);Preferences meta;String path="/drive-dtc/library.bin";uint32_t clock=SdClockPolicy::Default;
 if(meta.begin("drive-ota",true)){path=meta.getString("dtcFile",path);clock=SdClockPolicy::validated(meta.getUInt("sdClock",clock));meta.end();}
 bool mounted=false;
 for(unsigned attempt=0;attempt<2&&!mounted;attempt++){
  if(attempt){SD.end();SPI.end();clock=SdClockPolicy::Minimum;delay(20);}
  bool bus=SPI.begin(18,19,23,27);
  // The running panel keeps only one SD file open. Avoid reserving five FAT handles
  // while the Bluetooth stack and the recording filesystem share the heap.
  mounted=bus&&SD.begin(27,SPI,clock,"/sd",1,false);
  Serial.printf("DTC SD: tentativa=%u SPI=%lu montagem=%u heap=%u maiorBloco=%u arquivos=1\n",attempt+1,(unsigned long)clock,mounted?1:0,ESP.getFreeHeap(),ESP.getMaxAllocHeap());
 }
 if(!mounted){SD.end();SPI.end();setState(NoCard);return;}
 if(clock==SdClockPolicy::Minimum&&meta.begin("drive-ota",false)){if(meta.getUInt("sdClock",0)!=clock&&meta.putUInt("sdClock",clock)!=4)Serial.println("DTC SD: velocidade conservadora nao foi salva");meta.end();}
 if(!path.startsWith("/drive-dtc/")||path.indexOf("..")>=0||path.length()>100)path="/drive-dtc/library.bin";
 storage.file=SD.open(path,FILE_READ);if(!storage.file&&path!="/drive-dtc/library.bin")storage.file=SD.open("/drive-dtc/library.bin",FILE_READ);
 if(!storage.file){Serial.println("DTC SD: montagem OK; biblioteca ausente");setState(NoFile);return;}
 if(!database.open(DtcCatalog::Signature)||database.scopeCount()!=DtcCatalog::ScopeCount){storage.file.close();Serial.println("DTC SD: montagem OK; catalogo invalido ou erro de leitura");setState(Invalid);return;}
 rowCount=database.rows();Serial.printf("DTC SD: biblioteca pronta; definicoes=%lu\n",(unsigned long)rowCount.load());setState(Ready);
}
void begin(){if(queue)return;queue=xQueueCreate(8,sizeof(Request));Preferences p;if(p.begin("drive-dtc",true)){unsigned v=p.getUInt("scope",0);selected=p.getUInt("scopeTag",0)==DtcCatalog::Signature&&v<DtcCatalog::ScopeCount?v:0;p.end();}if(!queue)setState(ReadFailed);}
State state(){return (State)current.load();}uint32_t revision(){return changes.load();}uint32_t contextRevision(){return context.load();}uint32_t rows(){return rowCount.load();}
unsigned scope(){return selected;}
bool selectScope(unsigned value){if(value>=DtcCatalog::ScopeCount)return false;Preferences p;if(!p.begin("drive-dtc",false))return false;bool ok=p.putUInt("scopeTag",DtcCatalog::Signature)==4&&p.putUInt("scope",value)==4;p.end();if(!ok)return false;selected=value;clear();++context;++changes;return true;}
void unavailable(){serviceFailed=true;clear();rowCount=0;setState(ReadFailed);}
void retry(){if(serviceFailed||!queue){setState(ReadFailed);return;}clear();rowCount=0;current=Dormant;resetWanted=true;++context;++changes;}
bool lookup(uint16_t code,bool english,DtcDb::Result&out){
 auto s=state();if(s==NoCard||s==NoFile||s==Invalid||s==ReadFailed){out={};out.status=DtcDb::Unavailable;return true;}if(!queue){out={};out.status=DtcDb::Pending;return false;}
 unsigned slot=8;uint32_t oldest=~0U;Request request={};portENTER_CRITICAL(&guard);
 for(unsigned i=0;i<8;i++){auto&c=cache[i];if(c.state&&c.key.code==code&&c.key.scope==selected&&c.key.english==english){c.age=++age;if(c.state==2){out=c.result;portEXIT_CRITICAL(&guard);return true;}portEXIT_CRITICAL(&guard);out={};out.status=DtcDb::Pending;return false;}
  if(c.state!=1&&(!c.state||c.age<oldest)){oldest=c.state?c.age:0;slot=i;}}
 if(slot<8){auto&c=cache[slot];c.key={code,(uint16_t)selected,english};c.state=1;c.age=++age;c.ticket=++serial;request={(uint8_t)slot,c.ticket};}
 portEXIT_CRITICAL(&guard);out={};out.status=DtcDb::Pending;if(slot==8)return false;
 if(xQueueSend(queue,&request,0)!=pdTRUE){portENTER_CRITICAL(&guard);if(cache[slot].ticket==request.ticket)cache[slot].state=0;portEXIT_CRITICAL(&guard);}return false;
}
void work(){
 if(resetWanted.exchange(false)){storage.file.close();SD.end();SPI.end();}
 Request r;if(!queue||xQueueReceive(queue,&r,0)!=pdTRUE)return;Key key={};bool valid=false;portENTER_CRITICAL(&guard);if(r.slot<8&&cache[r.slot].state==1&&cache[r.slot].ticket==r.ticket){key=cache[r.slot].key;valid=true;}portEXIT_CRITICAL(&guard);if(!valid)return;
 if(state()==Dormant)mount();DtcDb::Result result;if(state()==Ready)database.lookup(key.code,key.scope,key.english,result);else result.status=DtcDb::Unavailable;
 if(result.status==DtcDb::IoError){rowCount=0;Serial.println("DTC SD: falha lendo registro; recarregue a biblioteca");setState(ReadFailed);}
 portENTER_CRITICAL(&guard);if(cache[r.slot].state==1&&cache[r.slot].ticket==r.ticket){cache[r.slot].result=result;cache[r.slot].state=2;}portEXIT_CRITICAL(&guard);++changes;
}
}
