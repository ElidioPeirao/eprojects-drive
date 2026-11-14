#pragma once
#include "DtcLibrary.h"
#include <LittleFS.h>
#include <esp_partition.h>
#include "RecordingStore.h"
#include "RecordingGraph.h"
namespace Recorder {
using namespace DriveRec;
struct FlashFiles {
 File writer,reader;uint32_t writeId=0,readId=0;unsigned buffered=0;
 String path(uint32_t id){char p[32];snprintf(p,sizeof(p),"/rec/%010lu.dlog",(unsigned long)id);return p;}
 bool begin(){
  if(!LittleFS.begin(false,"/drive",5,"spiffs")){
   auto*p=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_DATA_SPIFFS,"spiffs");if(!p)return false;
   uint8_t b[256];for(size_t off=0;off<p->size;off+=sizeof(b)){size_t n=min((size_t)sizeof(b),(size_t)(p->size-off));if(esp_partition_read(p,off,b,n)!=ESP_OK)return false;for(size_t i=0;i<n;i++)if(b[i]!=255)return false;}
   // Only an entirely erased, unused partition may be formatted automatically.
   if(!LittleFS.format()||!LittleFS.begin(false,"/drive",5,"spiffs"))return false;
  }
  return LittleFS.exists("/rec")||LittleFS.mkdir("/rec");
 }
 unsigned list(uint32_t*out,unsigned cap){unsigned n=0;File dir=LittleFS.open("/rec");for(File f=dir.openNextFile();f;f=dir.openNextFile()){String name=f.name();int slash=name.lastIndexOf('/');if(slash>=0)name=name.substring(slash+1);if(name.length()!=15||!name.endsWith(".dlog"))continue;String digits=name.substring(0,10);char*end=nullptr;uint32_t id=strtoul(digits.c_str(),&end,10);if(!id||!end||*end)continue;if(n<cap)out[n]=id;++n;}return n;}
 uint32_t used(){return LittleFS.usedBytes();}uint32_t total(){return LittleFS.totalBytes();}
 bool remove(uint32_t id){if(id==readId){reader.close();readId=0;}return LittleFS.remove(path(id));}
 bool create(uint32_t id,const void*b,unsigned n){if(writer)writer.close();writer=LittleFS.open(path(id),"w");writeId=id;buffered=0;if(!writer||writer.write((const uint8_t*)b,n)!=n)return false;writer.flush();return true;}
 bool append(uint32_t id,const void*b,unsigned n){if(id!=writeId||!writer){File f=LittleFS.open(path(id),"a");if(!f)return false;bool ok=f.write((const uint8_t*)b,n)==n;f.flush();return ok;}if(writer.write((const uint8_t*)b,n)!=n)return false;if(++buffered>=4){writer.flush();buffered=0;}return true;}
 bool flush(uint32_t id){if(writeId==id){writer.flush();writer.close();writeId=0;}return true;}
 bool read(uint32_t id,unsigned offset,void*b,unsigned n){if(id!=readId||!reader){reader.close();reader=LittleFS.open(path(id),"r");readId=id;}return reader&&reader.seek(offset)&&reader.read((uint8_t*)b,n)==n;}
 unsigned size(uint32_t id){File f=LittleFS.open(path(id),"r");return f?f.size():0;}
 bool repair(uint32_t id,unsigned keep,const uint8_t*end,unsigned n){File in=LittleFS.open(path(id),"r"),out=LittleFS.open("/rec/recover.tmp","w");if(!in||!out)return false;uint8_t b[256];for(unsigned off=0;off<keep;){unsigned take=min((unsigned)sizeof(b),keep-off);if(in.read(b,take)!=take||out.write(b,take)!=take)return false;off+=take;}if(out.write(end,n)!=n)return false;out.flush();out.close();in.close();if(readId==id){reader.close();readId=0;}return LittleFS.rename("/rec/recover.tmp",path(id));}
};
struct Entry{uint32_t id=0,duration=0,unixTime=0;uint16_t samples=0,reason=0;uint8_t channels=0,sim=0,active=0;};
struct State{bool ready=false,active=false;uint32_t revision=0,used=0,totalMs=0,activeId=0;unsigned count=0;Entry rows[MAX_SESSIONS];char message[80]={};};
struct View{uint32_t id=0,index=0,revision=0,request=0;bool ok=false;Header header;Record record;};
enum Op:uint8_t{START,SAMPLE,STOP,READ,GET,GRAPH,SEEK};
struct Job{Op op;Header header;Record record;uint32_t id=0,index=0,duration=0;Reason reason=MANUAL;};
struct Reply{char kind[16]={},body[520]={};};
Graph sharedGraph,cachedGraph,workGraph;
FlashFiles fs;Store<FlashFiles> store(fs);State shared,cached;View sharedView,cachedView;QueueHandle_t requests=nullptr,replies=nullptr;SemaphoreHandle_t mutex=nullptr;
bool pendingStart=false,closing=false,source=false;uint32_t began=0,nextSample=0,lastAt[CHANNELS]={},unixBase=0,unixAt=0,statusAt=0;int catalogCursor=-1;uint32_t listRevision=0;
DriveRec::Schedule schedule;Header captured;uint32_t dropped=0,stopTicket=0;std::atomic<uint32_t> stoppedTicket{0},startedTicket{0},pcEpoch{0};std::atomic<bool> startSucceeded{false},finalizationFailed{false};uint32_t startTicket=0;
void publish(const char*message=nullptr){xSemaphoreTake(mutex,portMAX_DELAY);shared.ready=store.ready;shared.active=store.current>=0;shared.activeId=shared.active?store.sessions[store.current].header.id:0;shared.count=store.count;shared.used=fs.used();shared.totalMs=store.duration();for(unsigned i=0;i<store.count;i++){auto&s=store.sessions[i];shared.rows[i]={s.header.id,s.duration,s.header.unixTime,s.samples,s.reason,s.header.count,s.header.simulated,(uint8_t)s.active};}snprintf(shared.message,sizeof(shared.message),"%s",message?message:store.error);++shared.revision;xSemaphoreGive(mutex);}
void processJob(const Job&j){
  if(j.op==START){bool ok=store.start(j.header);publish();startSucceeded.store(ok);startedTicket.store(j.id);}
  else if(j.op==SAMPLE){if(!store.append(j.record)&&store.current>=0){if(!store.stop((uint32_t)j.record.elapsed100*100,STORAGE_ERROR))finalizationFailed.store(true);}publish();}
  else if(j.op==STOP){if(!store.stop(j.duration,j.reason))finalizationFailed.store(true);publish();stoppedTicket=j.id;}
  else if(j.op==READ){View v;v.request=j.duration;v.id=j.id;v.index=j.index;auto*s=store.find(j.id);if(s){v.header=s->header;v.ok=store.record(j.id,j.index,v.record);}xSemaphoreTake(mutex,portMAX_DELAY);v.revision=sharedView.revision+1;sharedView=v;xSemaphoreGive(mutex);}
  else if(j.op==GRAPH){buildGraph(store,j.id,j.index,workGraph);xSemaphoreTake(mutex,portMAX_DELAY);workGraph.revision=sharedGraph.revision+1;sharedGraph=workGraph;xSemaphoreGive(mutex);}
  else if(j.op==SEEK){View v;v.request=j.duration;v.id=j.id;unsigned index=0;auto*s=store.find(j.id);if(s){v.header=s->header;v.ok=nearestRecord(store,j.id,j.index,index,v.record);v.index=index;}xSemaphoreTake(mutex,portMAX_DELAY);v.revision=sharedView.revision+1;sharedView=v;xSemaphoreGive(mutex);}
  else if(j.op==GET){if(j.duration!=pcEpoch.load())return;Reply reply;snprintf(reply.kind,sizeof(reply.kind),"rec_chunk");auto*s=store.find(j.id);if(!s||s->active){snprintf(reply.body,sizeof(reply.body),",\"id\":%lu,\"offset\":%lu,\"error\":\"Pare REC antes de baixar; arquivo indisponivel\"",(unsigned long)j.id,(unsigned long)j.index);}else{
   unsigned total=fs.size(j.id),take=j.index<total?min(176U,(unsigned)(total-j.index)):0;uint8_t data[176];bool ok=take&&fs.read(j.id,j.index,data,take);
   if(!ok)snprintf(reply.body,sizeof(reply.body),",\"id\":%lu,\"offset\":%lu,\"error\":\"Arquivo removido ou leitura invalida\"",(unsigned long)j.id,(unsigned long)j.index);
   else{int used=snprintf(reply.body,sizeof(reply.body),",\"id\":%lu,\"offset\":%lu,\"total\":%u,\"hex\":\"",(unsigned long)j.id,(unsigned long)j.index,total);static const char hex[]="0123456789abcdef";for(unsigned k=0;k<take;k++){reply.body[used++]=hex[data[k]>>4];reply.body[used++]=hex[data[k]&15];}reply.body[used++]='"';reply.body[used]=0;}
  }xQueueSend(replies,&reply,0);}
}
void worker(void*){
 store.begin();publish();Job j;
 for(;;){if(xQueueReceive(requests,&j,pdMS_TO_TICKS(100))==pdTRUE)processJob(j);DtcLibrary::work();}
}

bool submit(const Job&j){return requests&&xQueueSend(requests,&j,0)==pdTRUE;}
void poll(){if(mutex&&xSemaphoreTake(mutex,0)==pdTRUE){cached=shared;cachedView=sharedView;if(cachedGraph.revision!=sharedGraph.revision)cachedGraph=sharedGraph;xSemaphoreGive(mutex);}}
void begin(){DtcLibrary::begin();mutex=xSemaphoreCreateMutex();requests=xQueueCreate(8,sizeof(Job));replies=xQueueCreate(2,sizeof(Reply));if(!mutex||!requests||!replies){DtcLibrary::unavailable();snprintf(cached.message,sizeof(cached.message),"Memoria insuficiente para REC");return;}if(xTaskCreatePinnedToCore(worker,"rec-storage",6144,nullptr,1,nullptr,1)!=pdPASS){DtcLibrary::unavailable();snprintf(cached.message,sizeof(cached.message),"Falha iniciando armazenamento");}}
void feedback(const char*value){diagnosticLog.write("REC",value);if(mutex&&xSemaphoreTake(mutex,0)==pdTRUE){snprintf(shared.message,sizeof(shared.message),"%s",value);++shared.revision;xSemaphoreGive(mutex);}}
bool start(){poll();if(!cached.ready||cached.active||pendingStart||closing){diagnosticLog.write("REC",cached.ready?"Aguarde a gravacao atual.":cached.message);return false;}if(!dataSession()){feedback("Conecte o veiculo ou ative Modo Teste.");return false;}captured={};unsigned ids[SIGNAL_COUNT];unsigned n=selectedList(ids);if(!n||n>CHANNELS)return false;captured.count=n;captured.simulated=demoActive.load();captured.unixTime=unixBase?unixBase+(millis()-unixAt)/1000:0;for(unsigned i=0;i<n;i++){captured.ids[i]=ids[i];captured.mask|=1UL<<ids[i];}snprintf(captured.profile,sizeof(captured.profile),"%s",profileTitle().c_str());snprintf(captured.peer,sizeof(captured.peer),"%s",peerName.c_str());Job j;j.op=START;j.header=captured;j.id=startTicket+1;if(!submit(j))return false;++startTicket;pendingStart=true;began=millis();source=captured.simulated;closing=false;memset(lastAt,0,sizeof(lastAt));dropped=0;diagnosticLog.write("REC","Gravacao manual solicitada / intervalo 2,5s.");return true;}
void stop(Reason why=MANUAL){if((!cached.active&&!pendingStart)||closing)return;Job j;j.op=STOP;j.duration=min((uint32_t)(millis()-began),SESSION_MS);j.reason=why;j.id=stopTicket+1;if(submit(j)){++stopTicket;pendingStart=false;closing=true;schedule.armed=false;diagnosticLog.write("REC","Finalizando gravacao.");}}
void tick(){poll();if(pendingStart&&startedTicket.load()==startTicket&&(!startSucceeded.load()||cached.active)){pendingStart=false;if(startSucceeded.load()){began=millis();schedule.arm(began);}else schedule.armed=false;}
 if(closing&&stoppedTicket.load()==stopTicket){closing=false;dirty=true;}if(!cached.active||closing)return;
 if(source!=demoActive.load()){stop(SOURCE_CHANGE);return;}uint32_t now=millis(),elapsed=now-began;if(elapsed>=SESSION_MS){stop(LIMIT);return;}unsigned due=schedule.due(now);if(due==2){stop(LIMIT);return;}if(due!=1)return;
 Job j;j.op=SAMPLE;j.record.elapsed100=elapsed/100;
 for(unsigned i=0;i<captured.count;i++){unsigned id=captured.ids[i];uint32_t at=readings[id].at;int32_t value=readings[id].value;bool valid=dataSession()&&readings[id].valid&&at==readings[id].at&&value>=-8388608&&value<=8388607;if(valid){j.record.valid|=1U<<i;if(at!=lastAt[i])j.record.fresh|=1U<<i;j.record.values[i]=value;lastAt[i]=at;}}
 if(!submit(j)){++dropped;diagnosticLog.write("REC","Fila cheia: amostra nao gravada.");}dirty=true;
}
// Interactive Wi-Fi entry polls this once per loop; raw USB upload keeps its blocking guard.
int prepareUpdate(){poll();if(finalizationFailed.load())return -1;if(!cached.active&&!pendingStart&&!closing)return 1;stop(UPDATE);return 0;}
bool beforeUpdate(){poll();if(finalizationFailed.load()){Serial.println("REC nao finalizado. Reinicie para recuperar o arquivo antes de atualizar.");return false;}if(!cached.active&&!pendingStart&&!closing)return true;stop(UPDATE);uint32_t at=millis();while(millis()-at<6000){poll();if(!closing){if(!cached.active&&!pendingStart)return !finalizationFailed.load();stop(UPDATE);}if(closing&&stoppedTicket.load()==stopTicket){closing=false;return !finalizationFailed.load();}delay(20);}Serial.println("REC ocupado. Aguarde finalizar a gravacao e tente novamente.");return false;}
}
