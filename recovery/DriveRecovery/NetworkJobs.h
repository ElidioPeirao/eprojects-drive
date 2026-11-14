#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <SD.h>
#include <esp_http_client.h>
#include <esp_heap_caps.h>
#include <errno.h>
#include <esp_crt_bundle.h>
#include <esp_ota_ops.h>
#include <mbedtls/sha256.h>
#include <atomic>
#include <sys/time.h>
#include "ClockPolicy.h"
#include "BuildClock.h"
#include "HttpBufferPolicy.h"
#include "ReleaseFilter.h"
#include "RecoveryBuild.h"
namespace NetworkJobs {
struct Payload {String url,hash;uint32_t size=0;};
enum Kind {Scan,Connect,Json,FileDownload,Inspect,VerifyFiles};
enum Flow {ScanDone,BrowseConnected,ResumeConnected,ReleasePage,ManifestDone,InspectDone,FirmwareDone,DisplayDone,MaintenanceDone,FilesVerified};
struct WifiItem {String ssid;int rssi=0;bool locked=false;};
struct Request {
 uint32_t ticket=0;Kind kind=Json;Flow flow=ReleasePage;std::atomic<bool> cancel{false};
 String url,token,ssid,password,path,body,error,expectedVersion;size_t limit=0;unsigned page=0;
 Payload firmware,hmi,maintenance;bool hasMaintenance=false,checkFirmware=false,checkHmi=false,checkMaintenance=false;
 WifiItem wifi[32];int count=0;uint32_t savedTime=0,verifiedTime=0,elapsed=0;
 std::atomic<unsigned> step{0};std::atomic<uint32_t> bytes{0};uint32_t total=0;
 bool ok=false,firmwareMatch=false,maintenanceMatch=false,cachedFirmware=false,cachedHmi=false,cachedMaintenance=false;
};
inline QueueHandle_t incoming=nullptr,completed=nullptr;
inline bool stopped(Request&r){return r.cancel.load();}
inline bool apiAsset(const String&url){String prefix="https://api.github.com/repos/ElidioPeirao/eprojects-drive/releases/assets/";if(!url.startsWith(prefix)||url.length()==prefix.length())return false;for(unsigned i=prefix.length();i<url.length();i++)if(url[i]<'0'||url[i]>'9')return false;return true;}
inline bool signedAsset(const String&url){return url.startsWith("https://release-assets.githubusercontent.com/")||url.startsWith("https://objects.githubusercontent.com/");}
inline String hexDigest(uint8_t*hash){char out[65];for(int i=0;i<32;i++)sprintf(out+i*2,"%02x",hash[i]);out[64]=0;return out;}
inline bool verifyFile(const char*path,const Payload&p,Request&r){
 File f=SD.open(path);if(!f||f.size()!=p.size)return false;mbedtls_sha256_context c;mbedtls_sha256_init(&c);mbedtls_sha256_starts(&c,0);uint8_t buf[2048],hash[32];uint32_t at=0;
 while(at<p.size){if(stopped(r)){mbedtls_sha256_free(&c);return false;}size_t n=f.read(buf,min((uint32_t)sizeof(buf),p.size-at));if(!n){mbedtls_sha256_free(&c);return false;}mbedtls_sha256_update(&c,buf,n);at+=n;if(!(at%32768))vTaskDelay(1);}
 mbedtls_sha256_finish(&c,hash);mbedtls_sha256_free(&c);return p.hash==hexDigest(hash);
}
inline bool verifyPartition(const esp_partition_t*p,const Payload&asset,Request&r){
 if(!p||!asset.size||asset.size>p->size)return false;mbedtls_sha256_context c;mbedtls_sha256_init(&c);mbedtls_sha256_starts(&c,0);uint8_t buf[2048],hash[32];uint32_t at=0;
 while(at<asset.size){if(stopped(r)){mbedtls_sha256_free(&c);return false;}size_t n=min((uint32_t)sizeof(buf),asset.size-at);if(esp_partition_read(p,at,buf,n)!=ESP_OK){mbedtls_sha256_free(&c);return false;}mbedtls_sha256_update(&c,buf,n);at+=n;if(!(at%32768))vTaskDelay(1);}
 mbedtls_sha256_finish(&c,hash);mbedtls_sha256_free(&c);return asset.hash==hexDigest(hash);
}
class Http {
 Request&r;esp_http_client_handle_t handle=nullptr;String location,date;
 static esp_err_t event(esp_http_client_event_t*e){if(e->event_id==HTTP_EVENT_ON_HEADER&&e->header_key&&e->header_value){auto*self=static_cast<Http*>(e->user_data);if(!strcasecmp(e->header_key,"Location"))self->location=e->header_value;else if(!strcasecmp(e->header_key,"Date"))self->date=e->header_value;}return ESP_OK;}
 void close(){if(handle){esp_http_client_close(handle);esp_http_client_cleanup(handle);handle=nullptr;}}
 public:
 explicit Http(Request&request):r(request){}~Http(){close();}
 bool open(String url){
  for(unsigned redirect=0;redirect<4&&!stopped(r);redirect++){
   bool api=url.startsWith("https://api.github.com/");if(!api&&!signedAsset(url)){r.error="Endereco de download nao permitido.";return false;}
   size_t tx=HttpBufferPolicy::transmitBytes(url.length());if(!tx){r.error="Endereco de download excede o limite.";return false;}
   for(unsigned attempt=0;attempt<2;attempt++){
    if(stopped(r))return false;location="";date="";esp_http_client_config_t c={};c.url=url.c_str();c.timeout_ms=8000;c.crt_bundle_attach=esp_crt_bundle_attach;c.disable_auto_redirect=true;c.buffer_size=HttpBufferPolicy::ReceiveBytes;c.buffer_size_tx=tx;c.event_handler=event;c.user_data=this;c.tls_version=ESP_HTTP_CLIENT_TLS_VER_TLS_1_2;
    handle=esp_http_client_init(&c);if(!handle){r.error="Sem memoria para HTTPS.";return false;}
    bool headers=esp_http_client_set_header(handle,"User-Agent","DRIVE-Recovery/" RECOVERY_BUILD_VERSION)==ESP_OK;
    if(api){if(r.token.isEmpty()){r.error="Cadastre o token pelo USB.";return false;}String auth="Bearer "+r.token;headers=headers&&esp_http_client_set_header(handle,"Authorization",auth.c_str())==ESP_OK&&esp_http_client_set_header(handle,"Accept",apiAsset(url)?"application/octet-stream":"application/vnd.github+json")==ESP_OK&&esp_http_client_set_header(handle,"X-GitHub-Api-Version","2022-11-28")==ESP_OK;}
    if(!headers){r.error="Falha preparando cabecalhos HTTP.";return false;}
    Serial.printf("OTA HTTP: urlBytes=%u tx=%u rx=%u etapa=%s TLS=1.2 tentativa=%u\n",(unsigned)url.length(),(unsigned)tx,(unsigned)HttpBufferPolicy::ReceiveBytes,api?"API":"arquivo",attempt+1);
    uint32_t handshakeAt=millis();esp_err_t opened=esp_http_client_open(handle,0);Serial.printf("OTA TLS: tempoMs=%lu heap=%u maiorBloco=%u pilhaLivre=%u\n",(unsigned long)(millis()-handshakeAt),(unsigned)esp_get_free_heap_size(),(unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT),(unsigned)uxTaskGetStackHighWaterMark(nullptr));if(stopped(r))return false;
    if(opened!=ESP_OK){int tls=0,flags=0;esp_http_client_get_and_clear_last_tls_error(handle,&tls,&flags);Serial.printf("OTA HTTPS erro=%d TLS=%d flags=%d UTC=%lld\n",opened,tls,flags,(long long)time(nullptr));close();if(attempt==0&&flags==0&&(tls==0x7280||tls==-0x7280)){for(int i=0;i<10&&!stopped(r);i++)vTaskDelay(pdMS_TO_TICKS(50));continue;}r.error="Falha HTTPS ao acessar o servidor.";return false;}
    int64_t length=esp_http_client_fetch_headers(handle);if(stopped(r))return false;if(length<0){r.error="Falha HTTPS lendo cabecalhos.";return false;}
    uint32_t verified=0;if(ClockPolicy::serverDate(date.c_str(),BUILD_UTC_EPOCH,verified))r.verifiedTime=verified;
    int status=esp_http_client_get_status_code(handle);Serial.printf("OTA HTTP resposta: status=%d tamanho=%lld\n",status,(long long)length);if(status==200)return true;
    if(status==301||status==302||status==303||status==307||status==308){String next=location;close();if(!signedAsset(next)){r.error="Redirecionamento GitHub nao permitido.";return false;}url=next;break;}
    r.error=status==401||status==403?"Token expirado, sem permissao ou limite GitHub.":status==404?"Repositorio/arquivo privado indisponivel.":"GitHub HTTP "+String(status);return false;
   }
  }if(!stopped(r))r.error="Excesso de redirecionamentos.";return false;
 }
 int read(char*buf,int len){if(stopped(r))return -1;return esp_http_client_read(handle,buf,len);}
 bool complete(){return handle&&esp_http_client_is_complete_data_received(handle);}
};
inline bool connect(Request&r){
 if(r.ssid.isEmpty()){r.error="Selecione uma rede Wi-Fi.";return false;}bool reuse=WiFi.status()==WL_CONNECTED&&WiFi.SSID()==r.ssid&&WiFi.psk()==r.password;WiFi.setAutoReconnect(false);r.step=1;uint32_t start=millis();if(!reuse){WiFi.disconnect(false,false);WiFi.mode(WIFI_STA);WiFi.setSleep(false);WiFi.begin(r.ssid.c_str(),r.password.c_str());}r.password="";
 while(!stopped(r)&&WiFi.status()!=WL_CONNECTED&&millis()-start<20000)vTaskDelay(pdMS_TO_TICKS(25));
 if(stopped(r)){if(!reuse)WiFi.disconnect(false,false);return false;}if(WiFi.status()!=WL_CONNECTED){r.error="Wi-Fi nao conectou. Confira a senha.";return false;}
 Serial.printf("OTA REDE: reutilizada=%u associacaoMs=%lu\n",reuse?1:0,(unsigned long)(millis()-start));r.step=2;configTime(0,0,"pool.ntp.org","time.google.com","time.cloudflare.com");start=millis();while(!stopped(r)&&!ClockPolicy::usable(time(nullptr),BUILD_UTC_EPOCH)&&millis()-start<8000)vTaskDelay(pdMS_TO_TICKS(25));if(stopped(r))return false;
 if(!ClockPolicy::usable(time(nullptr),BUILD_UTC_EPOCH)){uint32_t seed=ClockPolicy::seed(BUILD_UTC_EPOCH,r.savedTime);if(!seed){r.error="Nao foi possivel preparar o horario seguro.";return false;}struct timeval tv={};tv.tv_sec=seed;settimeofday(&tv,nullptr);}return true;
}
inline bool scan(Request&r){WiFi.setAutoReconnect(false);WiFi.disconnect(false,false);WiFi.mode(WIFI_STA);WiFi.scanDelete();int count=WiFi.scanNetworks();if(stopped(r))return false;if(count<0){r.error="Nao foi possivel buscar redes Wi-Fi.";return false;}r.count=min(count,32);for(int i=0;i<r.count;i++){r.wifi[i].ssid=WiFi.SSID(i);r.wifi[i].rssi=WiFi.RSSI(i);r.wifi[i].locked=WiFi.encryptionType(i)!=WIFI_AUTH_OPEN;}return true;}
class HttpJsonReader {
 Http&http;Request&request;char buffer[1024];int at=0,count=0;
 public:size_t received=0;bool failed=false,excess=false;
 HttpJsonReader(Http&h,Request&r):http(h),request(r){}
 int read(){if(at==count){if(stopped(request)){failed=true;return -1;}if(received>=request.limit){char extra;int n=http.read(&extra,1);excess=n>0;failed=n<0;return -1;}count=http.read(buffer,min(sizeof(buffer),request.limit-received));at=0;if(count<=0){failed=count<0;return -1;}received+=count;vTaskDelay(1);}return (unsigned char)buffer[at++];}
 size_t readBytes(char*out,size_t size){size_t n=0;while(n<size){int c=read();if(c<0)break;out[n++]=(char)c;}return n;}
 bool finish(){int c;while((c=read())>=0)if(c!=' '&&c!='\r'&&c!='\n'&&c!='\t')return false;return !failed&&!excess&&http.complete();}
};
inline bool json(Request&r){
 Http h(r);if(!h.open(r.url))return false;
 if(r.flow==ReleasePage){
  HttpJsonReader reader(h,r);ReleaseFilter::Budget budget;ArduinoJson::JsonDocument doc(&budget);
  auto result=ReleaseFilter::parse(reader,doc,budget,true);
  Serial.printf("OTA JSON: resultado=%u recebidos=%u memoriaPico=%u\n",(unsigned)result,(unsigned)reader.received,(unsigned)budget.peak);
  if(stopped(r))return false;
  if(result!=ReleaseFilter::Ok){r.error=result==ReleaseFilter::NoMemory?"Sem memoria para filtrar versoes.":reader.excess?"Resposta de versoes acima do limite.":result==ReleaseFilter::Incomplete?"Resposta de versoes incompleta.":"Resposta de versoes invalida.";return false;}
  if(!reader.finish()){r.error=reader.excess?"Resposta de versoes acima do limite.":"Resposta HTTPS incompleta ou invalida.";return false;}
  size_t size=ArduinoJson::measureJson(doc);if(size>8192||!r.body.reserve(size)){r.error="Sem memoria para armazenar versoes.";return false;}
  size_t written=ArduinoJson::serializeJson(doc,r.body);if(written!=size||r.body.length()!=size){r.error="Falha armazenando lista de versoes.";return false;}
  Serial.printf("OTA JSON filtrado: recebidos=%u retidos=%u memoriaPico=%u\n",(unsigned)reader.received,(unsigned)size,(unsigned)budget.peak);return true;
 }
 char buf[1024];while(!stopped(r)){int n=h.read(buf,sizeof(buf));if(n<0){r.error="Download interrompido.";return false;}if(!n)break;if(r.body.length()+n>r.limit){r.error="Resposta maior que o limite.";return false;}if(!r.body.concat(buf,n)){r.error="Sem memoria para receber manifesto.";return false;}vTaskDelay(1);}
 if(!stopped(r)&&h.complete())return true;r.error="Resposta HTTPS incompleta.";return false;
}
enum DownloadResult{DownloadOk,StorageFault,NetworkFault,DownloadCancelled,IntegrityFault,NoSpace};
inline uint32_t cardClock=4000000;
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
  Serial.println("OTA SD: repetindo arquivo desde zero com SPI a 1 MHz");SD.end();cardClock=1000000;
  if(!SD.begin(27,SPI,cardClock)){r.error="Cartao nao respondeu ao reiniciar acesso.";return false;}
  if(!SD.exists("/drive-update")&&!SD.mkdir("/drive-update")){r.error="Falha preparando pasta de atualizacao no cartao.";return false;}r.error="";r.step=1;
 }
 return false;
}
inline bool inspect(Request&r){const auto*main=esp_partition_find_first(ESP_PARTITION_TYPE_APP,ESP_PARTITION_SUBTYPE_APP_OTA_0,"drive");if(main&&main->address==0x150000)r.firmwareMatch=verifyPartition(main,r.firmware,r);r.maintenanceMatch=!r.hasMaintenance||verifyPartition(esp_ota_get_running_partition(),r.maintenance,r);if(stopped(r))return false;r.cachedFirmware=verifyFile("/drive-update/firmware.bin",r.firmware,r);r.cachedHmi=verifyFile("/drive-update/display.tft",r.hmi,r);r.cachedMaintenance=r.hasMaintenance&&verifyFile("/drive-update/maintenance.bin",r.maintenance,r);return !stopped(r);}
inline void worker(void*){for(;;){Request*r=nullptr;if(xQueueReceive(incoming,&r,portMAX_DELAY)!=pdTRUE)continue;uint32_t at=millis();if(!stopped(*r)){switch(r->kind){case Scan:r->ok=scan(*r);break;case Connect:r->ok=connect(*r);break;case Json:r->ok=json(*r);break;case FileDownload:r->ok=download(*r);break;case Inspect:r->ok=inspect(*r);break;case VerifyFiles:r->ok=(!r->checkFirmware||verifyFile("/drive-update/firmware.bin",r->firmware,*r))&&(!r->checkHmi||verifyFile("/drive-update/display.tft",r->hmi,*r))&&(!r->checkMaintenance||verifyFile("/drive-update/maintenance.bin",r->maintenance,*r));if(!r->ok&&!stopped(*r))r->error="Arquivo ausente ou corrompido.";break;}}r->elapsed=millis()-at;r->password="";r->token="";xQueueSend(completed,&r,portMAX_DELAY);}}
inline bool begin(){incoming=xQueueCreate(2,sizeof(Request*));completed=xQueueCreate(4,sizeof(Request*));if(!incoming||!completed){if(incoming)vQueueDelete(incoming);if(completed)vQueueDelete(completed);incoming=completed=nullptr;return false;}if(xTaskCreatePinnedToCore(worker,"drive-net",12288,nullptr,1,nullptr,0)!=pdPASS){vQueueDelete(incoming);vQueueDelete(completed);incoming=completed=nullptr;return false;}return true;}
}
