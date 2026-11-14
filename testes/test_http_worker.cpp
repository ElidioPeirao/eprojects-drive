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
int attempts=0,cleanups=0,mode=0,inits=0,live=0;unsigned now=1000;bool validCert=true;std::vector<String>auths;
esp_http_client_handle_t esp_http_client_init(esp_http_client_config_t*c){assert(c->tls_version==12&&c->crt_bundle_attach==esp_crt_bundle_attach&&c->disable_auto_redirect&&c->buffer_size_tx>=2048);assert(live==0);inits++;live++;auto*p=new Client;p->c=*c;p->url=c->url;return p;}
int esp_http_client_set_header(Client*p,const char*k,const char*v){if(!strcmp(k,"Authorization"))p->auth=v;return ESP_OK;}
int esp_http_client_open(Client*p,int){attempts++;auths.push_back(p->auth);if((mode==1&&attempts==1)||(mode==8&&attempts==2))return 28674;if(mode==2||mode==3||mode==4)return 28674;return ESP_OK;}
void esp_http_client_get_and_clear_last_tls_error(Client*,int*t,int*f){*t=mode==4?0x1234:0x7280;*f=mode==3?8:0;}
int esp_http_client_set_url(Client*p,const char*url){p->url=url;p->status=200;return ESP_OK;}void esp_http_client_close(Client*){}void esp_http_client_cleanup(Client*p){cleanups++;live--;delete p;}
int64_t esp_http_client_fetch_headers(Client*p){if((mode==5||mode==6)&&p->url.startsWith("https://api.github.com/")){p->status=302;String next=mode==5?"https://release-assets.githubusercontent.com/":"https://evil.invalid/";next+=std::string(900,'x');char key[]="Location";esp_http_client_event_t e={HTTP_EVENT_ON_HEADER,key,next.data(),p->c.user_data};p->c.event_handler(&e);}if(mode==7)p->status=401;if(mode==9){char key[]="Connection",value[]="close";esp_http_client_event_t e={HTTP_EVENT_ON_HEADER,key,value,p->c.user_data};p->c.event_handler(&e);}return 100;}
int esp_http_client_get_status_code(Client*p){return p->status;}int esp_http_client_read(Client*,char*,int){return 0;}bool esp_http_client_is_complete_data_received(Client*){return mode!=10;}
constexpr int MALLOC_CAP_8BIT=0;unsigned millis(){return now;}unsigned esp_get_free_heap_size(){return 100000;}unsigned heap_caps_get_largest_free_block(int){return 70000;}unsigned uxTaskGetStackHighWaterMark(void*){return 4000;}
struct Log{template<class...T>void printf(const char*,T...){}}Serial;void vTaskDelay(unsigned){}
#define pdMS_TO_TICKS(n) (n)
struct HttpConnection {
 esp_http_client_handle_t handle=nullptr;String location,date;bool api=false,serverClose=false;size_t tx=0;uint32_t idleAt=0;
 static esp_err_t event(esp_http_client_event_t*e){if(e->event_id==HTTP_EVENT_ON_HEADER&&e->header_key&&e->header_value){auto*self=static_cast<HttpConnection*>(e->user_data);if(!strcasecmp(e->header_key,"Location"))self->location=e->header_value;else if(!strcasecmp(e->header_key,"Date"))self->date=e->header_value;else if(!strcasecmp(e->header_key,"Connection")&&!strcasecmp(e->header_value,"close"))self->serverClose=true;}return ESP_OK;}
 void drop(){if(handle){esp_http_client_close(handle);esp_http_client_cleanup(handle);handle=nullptr;}api=false;idleAt=0;tx=0;location="";date="";serverClose=false;}
 void expire(){if(handle&&idleAt&&millis()-idleAt>=15000)drop();}
};
inline HttpConnection httpConnection;
class Http {
 Request&r;bool accepted=false;
 void close(){accepted=false;httpConnection.drop();}
 public:
 explicit Http(Request&request):r(request){}~Http(){auto&c=httpConnection;if(accepted&&!stopped(r)&&c.handle&&c.api&&!c.serverClose&&esp_http_client_is_complete_data_received(c.handle)){c.idleAt=millis();}else close();}
 bool open(String url){
  for(unsigned redirect=0;redirect<4&&!stopped(r);redirect++){
   bool api=url.startsWith("https://api.github.com/");if(!api&&!signedAsset(url)){r.error="Endereco de download nao permitido.";return false;}
   size_t tx=HttpBufferPolicy::transmitBytes(url.length());if(!tx){r.error="Endereco de download excede o limite.";return false;}
   for(unsigned attempt=0;attempt<2;attempt++){
    if(stopped(r))return false;auto&c=httpConnection;c.expire();bool reused=c.handle&&c.api&&api&&c.tx>=tx;
    if(!reused)c.drop();c.location="";c.date="";c.serverClose=false;c.idleAt=0;
    if(reused){if(esp_http_client_set_url(c.handle,url.c_str())!=ESP_OK){close();r.error="Falha preparando endereco HTTPS.";return false;}}
    else{esp_http_client_config_t config={};config.url=url.c_str();config.timeout_ms=8000;config.crt_bundle_attach=esp_crt_bundle_attach;config.disable_auto_redirect=true;config.buffer_size=HttpBufferPolicy::ReceiveBytes;config.buffer_size_tx=tx;config.event_handler=HttpConnection::event;config.user_data=&c;config.tls_version=ESP_HTTP_CLIENT_TLS_VER_TLS_1_2;c.handle=esp_http_client_init(&config);c.api=api;c.tx=tx;if(!c.handle){r.error="Sem memoria para HTTPS.";return false;}}
    bool headers=esp_http_client_set_header(c.handle,"User-Agent","DRIVE-Recovery/" RECOVERY_BUILD_VERSION)==ESP_OK;
    if(api){if(r.token.isEmpty()){r.error="Cadastre o token pelo USB.";return false;}String auth="Bearer "+r.token;headers=headers&&esp_http_client_set_header(c.handle,"Authorization",auth.c_str())==ESP_OK&&esp_http_client_set_header(c.handle,"Accept",apiAsset(url)?"application/octet-stream":"application/vnd.github+json")==ESP_OK&&esp_http_client_set_header(c.handle,"X-GitHub-Api-Version","2022-11-28")==ESP_OK;}
    if(!headers){r.error="Falha preparando cabecalhos HTTP.";return false;}
    Serial.printf("OTA HTTP: urlBytes=%u tx=%u rx=%u etapa=%s TLS=1.2 tentativa=%u reutilizada=%u\n",(unsigned)url.length(),(unsigned)tx,(unsigned)HttpBufferPolicy::ReceiveBytes,api?"API":"arquivo",attempt+1,reused?1:0);
    uint32_t at=millis();esp_err_t opened=esp_http_client_open(c.handle,0);Serial.printf("OTA TLS: tempoMs=%lu heap=%u maiorBloco=%u pilhaLivre=%u\n",(unsigned long)(millis()-at),(unsigned)esp_get_free_heap_size(),(unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT),(unsigned)uxTaskGetStackHighWaterMark(nullptr));if(stopped(r))return false;
    if(opened!=ESP_OK){int tls=0,flags=0;esp_http_client_get_and_clear_last_tls_error(c.handle,&tls,&flags);Serial.printf("OTA HTTPS erro=%d TLS=%d flags=%d\n",opened,tls,flags);close();if(attempt==0&&flags==0&&(reused||tls==0x7280||tls==-0x7280)){for(int i=0;i<10&&!stopped(r);i++)vTaskDelay(pdMS_TO_TICKS(50));continue;}r.error="Falha HTTPS ao acessar o servidor.";return false;}
    int64_t length=esp_http_client_fetch_headers(c.handle);if(stopped(r))return false;if(length<0){close();if(reused&&attempt==0)continue;r.error="Falha HTTPS lendo cabecalhos.";return false;}
    uint32_t verified=0;if(ClockPolicy::serverDate(c.date.c_str(),BUILD_UTC_EPOCH,verified))r.verifiedTime=verified;
    int status=esp_http_client_get_status_code(c.handle);Serial.printf("OTA HTTP resposta: status=%d tamanho=%lld\n",status,(long long)length);if(status==200){accepted=true;return true;}
    if(status==301||status==302||status==303||status==307||status==308){String next=c.location;close();if(!signedAsset(next)){r.error="Redirecionamento GitHub nao permitido.";return false;}url=next;break;}
    r.error=status==401||status==403?"Token expirado, sem permissao ou limite GitHub.":status==404?"Repositorio/arquivo privado indisponivel.":"GitHub HTTP "+String(status);return false;
   }
  }if(!stopped(r))r.error="Excesso de redirecionamentos.";return false;
 }
 int read(char*buf,int len){if(stopped(r)||!httpConnection.handle)return -1;return esp_http_client_read(httpConnection.handle,buf,len);}
 bool complete(){return httpConnection.handle&&esp_http_client_is_complete_data_received(httpConnection.handle);}
};
void reset(int v){httpConnection.drop();mode=v;attempts=cleanups=inits=live=0;now=1000;auths.clear();}
int main(){
 for(int m=0;m<=7;m++){reset(m);Request r;{Http h(r);bool ok=h.open("https://api.github.com/repos/ElidioPeirao/eprojects-drive/releases/latest");assert(ok==(m==0||m==1||m==5));if(m==1||m==2)assert(attempts==2);if(m==3||m==4)assert(attempts==1);if(m==5)assert(auths.size()==2&&auths[0]=="Bearer fixture"&&auths[1].empty());if(m==6)assert(attempts==1);if(m==7)assert(r.error.find("Token")!=std::string::npos);}httpConnection.drop();assert(cleanups==inits&&live==0);}
 reset(0);{Request a;Http h(a);assert(h.open("https://api.github.com/repos/test/latest"));}assert(inits==1&&cleanups==0&&live==1);{Request b;Http h(b);assert(h.open("https://api.github.com/repos/test/manifest"));}assert(inits==1&&attempts==2&&live==1);now+=15000;httpConnection.expire();assert(live==0&&cleanups==1);
 reset(8);{Request a;Http h(a);assert(h.open("https://api.github.com/repos/test/latest"));}{Request b;Http h(b);assert(h.open("https://api.github.com/repos/test/manifest"));}assert(attempts==3&&inits==2);httpConnection.drop();assert(cleanups==2);
 for(int m:{9,10}){reset(m);{Request a;Http h(a);assert(h.open("https://api.github.com/repos/test/latest"));}assert(live==0&&cleanups==1);}
 reset(0);{Request a;Http h(a);assert(h.open("https://api.github.com/repos/test/latest"));a.cancel=true;}assert(live==0);
 reset(0);Request empty;empty.token="";{Http h(empty);assert(!h.open("https://api.github.com/repos/test"));}assert(attempts==0&&cleanups==1);
 puts("Actual HTTP pool: stable event storage, one live TLS handle, API reuse, idle expiry, stale-socket fresh retry, server close/incomplete/cancel cleanup, certificate validation and no token forwarding passed.");
}
