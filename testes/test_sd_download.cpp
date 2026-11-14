#include <string>
#include <map>
#include <vector>
#include <algorithm>
#include <atomic>
#include <cstring>
#include <cassert>
#include <cerrno>
#include <cstdio>
#include "../recovery/DriveRecovery/SdClockPolicy.h"
using std::min;
struct String:std::string{using std::string::string;using std::string::operator=;String(const std::string&s):std::string(s){}};
struct Payload{String url="https://api.github.com/asset",hash="expected";uint32_t size=8192;};struct Request{Payload firmware;String path="/drive-update/firmware.bin",error;std::atomic<bool>cancel{false};std::atomic<unsigned>step{0};std::atomic<uint32_t>bytes{0};};
std::vector<uint8_t>image;std::map<std::string,std::vector<uint8_t>>files;unsigned mountedCount=0,httpCount=0,httpLive=0,fileLive=0;int mode=0;Request*active=nullptr;bool mountWorks=true;uint64_t capacity=2000000;
bool stopped(Request&r){return r.cancel.load();}void vTaskDelay(unsigned){}int SPI=0;constexpr int FILE_WRITE=1;
struct Log{template<class...T>void printf(const char*,T...){}void println(const char*){}}Serial;
struct File{String path;bool open=true;File(String p):path(p){files[p].clear();fileLive++;}File(const File&)=delete;~File(){close();}operator bool()const{return open;}uint32_t position(){return files[path].size();}size_t write(const uint8_t*b,size_t n){assert(n<=512);auto&v=files[path];if((mode==1||mode==2)&&v.size()>=1536&&(mode==2||!mountedCount)){errno=5;return 0;}if(mode==3)n=min(n,(size_t)99);v.insert(v.end(),b,b+n);if(mode==4&&!mountedCount&&v.size()==n)v[0]^=1;if(mode==7&&active)active->cancel=true;return n;}void flush(){}uint32_t size(){return files[path].size()-(mode==8&&!mountedCount?1:0);}void close(){if(open){open=false;fileLive--;}}};
struct Disk{bool exists(const String&p){return p=="/drive-update"||files.count(p);}bool remove(const String&p){files.erase(p);return true;}uint64_t totalBytes(){return capacity;}uint64_t usedBytes(){uint64_t n=0;for(auto&v:files)n+=v.second.size();return n;}File open(const String&p,int){return File(p);}bool rename(const String&a,const String&b){if(!files.count(a))return false;files[b]=files[a];files.erase(a);return true;}void end(){assert(fileLive==0&&httpLive==0);}bool begin(int,int&,uint32_t hz){assert(hz==SdClockPolicy::Minimum);mountedCount++;return mountWorks;}bool mkdir(const char*){return true;}}SD;
class Http{size_t at=0;public:explicit Http(Request&){httpLive++;}~Http(){httpLive--;}bool open(const String&){httpCount++;return mode!=9;}int read(char*b,size_t n){if(mode==5&&at>=2048)return -1;n=min(n,image.size()-at);memcpy(b,image.data()+at,n);at+=n;return n;}bool complete(){return at==image.size();}};
bool verifyFile(const char*path,const Payload&p,Request&r){auto it=files.find(path);return !r.cancel&&it!=files.end()&&it->second.size()==p.size&&it->second==image;}
enum DownloadResult{DownloadOk,StorageFault,NetworkFault,DownloadCancelled,IntegrityFault,NoSpace};
inline uint32_t cardClock=SdClockPolicy::Default;
inline DownloadResult downloadAttempt(Request&r){
 const Payload&p=r.firmware;String temporary=r.path+".part";
 if(SD.exists(temporary)&&!SD.remove(temporary)){r.error="Nao foi possivel limpar arquivo temporario no cartao.";return StorageFault;}
 uint64_t capacity=SD.totalBytes(),used=SD.usedBytes();Serial.printf("OTA SD: clock=%lu capacidade=%llu usado=%llu arquivoBytes=%lu\n",(unsigned long)cardClock,(unsigned long long)capacity,(unsigned long long)used,(unsigned long)p.size);
 if(!capacity||used>capacity){r.error="Cartao nao respondeu ao consultar espaco.";return StorageFault;}
 if(capacity-used<(uint64_t)p.size+65536){r.error="Sem espaco livre no cartao.";return NoSpace;}
 Http h(r);if(!h.open(p.url))return stopped(r)?DownloadCancelled:NetworkFault;
 File f=SD.open(temporary,FILE_WRITE);if(!f){Serial.printf("OTA SD: abertura falhou errno=%d\n",errno);r.error="Nao foi possivel criar arquivo no SD.";return StorageFault;}
 uint8_t buf[2048];uint32_t at=0;
 while(!stopped(r)&&at<p.size){
  int n=h.read((char*)buf,min((uint32_t)sizeof(buf),p.size-at));if(n<=0){r.error="Download incompleto. Tente novamente.";return NetworkFault;}
  size_t written=0;while(written<(size_t)n){if(stopped(r))return DownloadCancelled;size_t amount=min((size_t)512,(size_t)n-written);uint32_t before=f.position();errno=0;size_t count=f.write(buf+written,amount);int error=errno;uint32_t after=f.position();
   if(!count||count>amount||after!=before+count){Serial.printf("OTA SD: escrita falhou offset=%lu pedido=%u gravado=%u posicao=%lu errno=%d\n",(unsigned long)(at+written),(unsigned)amount,(unsigned)count,(unsigned long)after,error);r.error="Falha ao gravar no cartao.";return StorageFault;}written+=count;
  }
  at+=n;r.bytes=at;vTaskDelay(1);
 }
 f.flush();uint32_t diskSize=f.size();f.close();if(stopped(r))return DownloadCancelled;
 if(diskSize!=p.size){Serial.printf("OTA SD: tamanho gravado=%lu esperado=%lu\n",(unsigned long)diskSize,(unsigned long)p.size);r.error="Tamanho gravado no cartao incorreto.";return StorageFault;}
 char extra;if(h.read(&extra,1)!=0||!h.complete()){r.error="Tamanho da resposta HTTPS incorreto.";return NetworkFault;}
 if(!verifyFile(temporary.c_str(),p,r)){if(stopped(r))return DownloadCancelled;r.error="SHA-256 do arquivo no cartao incorreto.";return IntegrityFault;}
 if(stopped(r))return DownloadCancelled;
 if(SD.exists(r.path)&&!SD.remove(r.path)){r.error="Falha substituindo arquivo no SD.";return StorageFault;}
 if(!SD.rename(temporary,r.path)){r.error="Falha finalizando arquivo no SD.";return StorageFault;}
 Serial.printf("OTA SD: arquivo confirmado bytes=%lu\n",(unsigned long)p.size);return DownloadOk;
}
inline bool download(Request&r){
 if(verifyFile(r.path.c_str(),r.firmware,r))return true;if(stopped(r))return false;
 for(unsigned attempt=0;attempt<2;attempt++){
  if(stopped(r))return false;r.bytes=0;auto result=downloadAttempt(r);if(result==DownloadOk)return true;
  if(stopped(r)||attempt||!(result==StorageFault||result==IntegrityFault))return false;
  SD.end();cardClock=SdClockPolicy::Minimum;Serial.printf("OTA SD: repetindo arquivo desde zero com SPI a %lu kHz\n",(unsigned long)(cardClock/1000));
  if(!SD.begin(27,SPI,cardClock)){r.error="Cartao nao respondeu ao reiniciar acesso.";return false;}
  if(!SD.exists("/drive-update")&&!SD.mkdir("/drive-update")){r.error="Falha preparando pasta de atualizacao no cartao.";return false;}r.error="";r.step=1;
 }
 return false;
}
void reset(int fault){mode=fault;files.clear();mountedCount=httpCount=httpLive=fileLive=0;mountWorks=true;capacity=2000000;image.resize(8192);for(size_t i=0;i<image.size();i++)image[i]=(i*31)&255;cardClock=SdClockPolicy::Default;}
int main(){
 for(int fault:{0,1,3,4,8}){reset(fault);Request r;active=&r;assert(download(r));assert(files[r.path]==image&&files.count(r.path+".part")==0);assert(!fileLive&&!httpLive);assert(httpCount==((fault==1||fault==4||fault==8)?2:1));if(fault==1||fault==4||fault==8)assert(mountedCount==1&&r.step==1&&cardClock==SdClockPolicy::Minimum);}
 reset(2);{Request r;active=&r;assert(!download(r)&&httpCount==2&&mountedCount==1&&!files.count(r.path));}
 reset(1);mountWorks=false;{Request r;active=&r;assert(!download(r)&&httpCount==1&&mountedCount==1);}
 reset(5);{Request r;active=&r;assert(!download(r)&&httpCount==1&&mountedCount==0&&!files.count(r.path));}
 reset(7);{Request r;active=&r;assert(!download(r)&&r.cancel&&mountedCount==0&&!files.count(r.path));}
 reset(9);{Request r;active=&r;assert(!download(r)&&httpCount==1&&mountedCount==0);}
 reset(0);capacity=1000;{Request r;active=&r;assert(!download(r)&&httpCount==0&&mountedCount==0);}
 reset(2);{Request r;active=&r;files[r.path]=image;assert(download(r)&&httpCount==0);}
 reset(0);capacity=8192+65536;{Request r;active=&r;files[r.path+".part"].resize(8192);assert(download(r)&&files[r.path]==image);}
 assert(fileLive==0&&httpLive==0);puts("Actual SD download: valid cache, short writes, one full retry after write/integrity/size failure, slow remount, persistent failure, failed mount, network failure, cancellation, no space and stale .part reclamation passed. No flash writes involved.");
}
