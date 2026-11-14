#include <string>
#include <vector>
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <cstring>
#include <algorithm>
#include <strings.h>
#include <sys/time.h>
#include "../recovery/DriveRecovery/ClockPolicy.h"
#include "../recovery/DriveRecovery/RecoveryBuild.h"
#include "../recovery/DriveRecovery/BuildClock.h"
#include "../recovery/DriveRecovery/HttpBufferPolicy.h"
struct String:std::string{using std::string::string;using std::string::operator=;String(const std::string&s):std::string(s){}String(unsigned n):std::string(std::to_string(n)){}bool isEmpty()const{return empty();}bool startsWith(const String&s)const{return rfind(s,0)==0;}};
struct Request{String token="fixture",error;bool cancel=false;uint32_t verifiedTime=0;};bool stopped(Request&r){return r.cancel;}
bool apiAsset(const String&u){return u.startsWith("https://api.github.com/repos/ElidioPeirao/eprojects-drive/releases/assets/");}
bool signedAsset(const String&u){return u.startsWith("https://release-assets.githubusercontent.com/")||u.startsWith("https://objects.githubusercontent.com/");}
using esp_err_t=int;constexpr int ESP_OK=0,HTTP_EVENT_ON_HEADER=1,ESP_HTTP_CLIENT_TLS_VER_TLS_1_2=12;
struct esp_http_client_event_t{int event_id;char*header_key;char*header_value;void*user_data;};
int esp_crt_bundle_attach(void*){return 0;}
struct esp_http_client_config_t{const char*url;int timeout_ms;int(*crt_bundle_attach)(void*);bool disable_auto_redirect;size_t buffer_size,buffer_size_tx;esp_err_t(*event_handler)(esp_http_client_event_t*);void*user_data;int tls_version;};
struct Client{esp_http_client_config_t c;String url,auth;int status=200;};using esp_http_client_handle_t=Client*;
int attempts=0,cleanups=0,mode=0;bool validCert=true;std::vector<String>auths;
esp_http_client_handle_t esp_http_client_init(esp_http_client_config_t*c){assert(c->tls_version==12&&c->crt_bundle_attach==esp_crt_bundle_attach&&c->disable_auto_redirect&&c->buffer_size_tx>=2048);auto*p=new Client;p->c=*c;p->url=c->url;return p;}
int esp_http_client_set_header(Client*p,const char*k,const char*v){if(!strcmp(k,"Authorization"))p->auth=v;return ESP_OK;}
int esp_http_client_open(Client*p,int){attempts++;auths.push_back(p->auth);if(mode==1&&attempts==1)return 28674;if(mode==2||mode==3||mode==4)return 28674;return ESP_OK;}
void esp_http_client_get_and_clear_last_tls_error(Client*,int*t,int*f){*t=mode==4?0x1234:0x7280;*f=mode==3?8:0;}
void esp_http_client_close(Client*){}void esp_http_client_cleanup(Client*p){cleanups++;delete p;}
int64_t esp_http_client_fetch_headers(Client*p){if((mode==5||mode==6)&&p->url.startsWith("https://api.github.com/")){p->status=302;String next=mode==5?"https://release-assets.githubusercontent.com/":"https://evil.invalid/";next+=std::string(900,'x');char key[]="Location";esp_http_client_event_t e={HTTP_EVENT_ON_HEADER,key,next.data(),p->c.user_data};p->c.event_handler(&e);}if(mode==7)p->status=401;return 100;}
int esp_http_client_get_status_code(Client*p){return p->status;}int esp_http_client_read(Client*,char*,int){return 0;}bool esp_http_client_is_complete_data_received(Client*){return true;}
constexpr int MALLOC_CAP_8BIT=0;unsigned millis(){return 0;}unsigned esp_get_free_heap_size(){return 100000;}unsigned heap_caps_get_largest_free_block(int){return 70000;}unsigned uxTaskGetStackHighWaterMark(void*){return 4000;}
struct Log{template<class...T>void printf(const char*,T...){}}Serial;void vTaskDelay(unsigned){}
#define pdMS_TO_TICKS(n) (n)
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
void reset(int v){mode=v;attempts=cleanups=0;auths.clear();}
int main(){
 for(int m=0;m<=7;m++){reset(m);Request r;{Http h(r);bool ok=h.open("https://api.github.com/repos/ElidioPeirao/eprojects-drive/releases?per_page=5&page=1");assert(ok==(m==0||m==1||m==5));if(m==1||m==2)assert(attempts==2);if(m==3||m==4)assert(attempts==1);if(m==5){assert(auths.size()==2&&auths[0]=="Bearer fixture"&&auths[1].empty());}if(m==6)assert(attempts==1);if(m==7)assert(r.error.find("Token")!=std::string::npos);}assert(cleanups==attempts);}
 reset(0);Request empty;empty.token="";{Http h(empty);assert(!h.open("https://api.github.com/repos/test"));}assert(attempts==0&&cleanups==1);
 reset(0);Request cancelled;cancelled.cancel=true;{Http h(cancelled);assert(!h.open("https://api.github.com/repos/test"));}assert(attempts==0);
 puts("Actual HTTPS client: TLS 1.2 and certificate bundle required; EOF-only bounded retry, certificate errors stop, API token isolated from redirects, untrusted redirect rejected, 401 and cancellation passed.");
}
