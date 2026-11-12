#pragma once
#include "RecordingFormat.h"
namespace DriveRec {
// Fs owns all file I/O. This store is run exclusively by the storage worker.
template<class Fs>class Store{
public:
 Fs&fs;Summary sessions[MAX_SESSIONS]={};unsigned count=0;int current=-1;uint32_t nextId=1;uint16_t lastElapsed=0;bool ready=false;const char*error="";
 explicit Store(Fs&f):fs(f){}
 uint32_t duration()const{uint32_t n=0;for(unsigned i=0;i<count;i++)n+=sessions[i].duration;return n;}
 bool eraseOldest(){if(!count||current==0)return false;if(!fs.remove(sessions[0].header.id))return false;for(unsigned i=1;i<count;i++)sessions[i-1]=sessions[i];--count;if(current>0)--current;return true;}
 bool prune(){while(duration()>RETAIN_MS||fs.used()>MAX_BYTES||fs.total()-fs.used()<RESERVE){if(!eraseOldest()){error="Sem margem de armazenamento";return false;}}return true;}
 bool begin(){ready=fs.begin();if(!ready){error="Armazenamento indisponivel; dados preservados";return false;}uint32_t ids[MAX_SESSIONS+1]={};unsigned n=fs.list(ids,MAX_SESSIONS+1);if(n>MAX_SESSIONS){error="Excesso de arquivos; armazenamento preservado";ready=false;return false;}for(unsigned i=0;i<n;i++)for(unsigned j=i+1;j<n;j++)if(ids[j]<ids[i]){uint32_t v=ids[i];ids[i]=ids[j];ids[j]=v;}
  uint8_t b[HEADER_SIZE];for(unsigned i=0;i<n;i++){if(ids[i]>=nextId)nextId=ids[i]+1;if(!fs.read(ids[i],0,b,HEADER_SIZE))continue;Header h;if(!decodeHeader(b,h)||h.id!=ids[i])continue;Summary s;s.header=h;Record r;bool ended=false;uint16_t previous=0;for(unsigned k=0;k<MAX_RECORDS+1;k++){if(!fs.read(ids[i],HEADER_SIZE+k*RECORD_SIZE,b,RECORD_SIZE))break;if(footer(b,s.samples,s.duration,s.reason)){ended=true;break;}if(k>=MAX_RECORDS||!decodeRecord(b,r)||(r.valid&~((1U<<h.count)-1))||(k&&r.elapsed100<=previous))break;previous=r.elapsed100;s.samples++;s.duration=recordDuration(r);}if(!ended){encodeFooter(s.duration,s.samples,POWER_LOSS,b);if(!fs.repair(ids[i],HEADER_SIZE+s.samples*RECORD_SIZE,b,RECORD_SIZE)){error="Falha recuperando arquivo; dados preservados";ready=false;return false;}}sessions[count++]=s;}
  if(!prune()){ready=false;return false;}return true;
 }
 bool start(Header h){if(!ready||current>=0){error="Aguarde a gravacao atual";return false;}if(!prune())return false;if(count==MAX_SESSIONS&&!eraseOldest()){error="Limite de sessoes";return false;}if(!nextId){error="Limite de identificadores";return false;}h.id=nextId++;uint8_t b[HEADER_SIZE];encodeHeader(h,b);Header checked;if(!decodeHeader(b,checked)){error="Selecao de sensores invalida";return false;}if(!fs.create(h.id,b,HEADER_SIZE)){error="Falha criando gravacao";return false;}lastElapsed=0;lastElapsed=0;current=count++;sessions[current]={};sessions[current].header=h;sessions[current].active=true;error="";return true;}
 bool append(const Record&r){if(current<0)return false;auto&s=sessions[current];if(s.samples>=MAX_RECORDS){error="Limite de 30 minutos";return false;}if((r.valid&~((1U<<s.header.count)-1))||(s.samples&&r.elapsed100<=lastElapsed)){error="Amostra fora da sequencia ou selecao";return false;}if((r.valid&~((1U<<s.header.count)-1))||(s.samples&&r.elapsed100<=lastElapsed)){error="Amostra fora da sequencia ou selecao";return false;}uint8_t b[RECORD_SIZE];if(!encodeRecord(r,b)){error="Valor fora do formato";return false;}if(!fs.append(s.header.id,b,RECORD_SIZE)){error="Falha gravando arquivo";return false;}s.samples++;lastElapsed=r.elapsed100;s.duration=recordDuration(r);if(!prune()){ready=false;return false;}return true;}
 bool stop(uint32_t ms,Reason reason){if(current<0)return true;auto&s=sessions[current];uint8_t b[RECORD_SIZE];encodeFooter(ms>SESSION_MS?SESSION_MS:ms,s.samples,reason,b);bool appended=fs.append(s.header.id,b,RECORD_SIZE);bool flushed=fs.flush(s.header.id);bool ok=appended&&flushed;if(ok){s.duration=ms>SESSION_MS?SESSION_MS:ms;s.reason=reason;}else {error="Falha ao finalizar; recuperar no reinicio";ready=false;}s.active=false;current=-1;prune();return ok;}
 const Summary*find(uint32_t id)const{for(unsigned i=0;i<count;i++)if(sessions[i].header.id==id)return &sessions[i];return nullptr;}
 bool record(uint32_t id,unsigned index,Record&r){const auto*s=find(id);if(!s||s->active||index>=s->samples)return false;uint8_t b[RECORD_SIZE];return fs.read(id,HEADER_SIZE+index*RECORD_SIZE,b,RECORD_SIZE)&&decodeRecord(b,r);}
};
}
