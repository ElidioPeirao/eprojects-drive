#include <Arduino.h>
#include <WiFi.h>
#include <SD.h>
#include <SPI.h>
#include <Preferences.h>
#include <esp_http_client.h>
#include <esp_crt_bundle.h>
#include <esp_ota_ops.h>
#include <mbedtls/sha256.h>
#include <cJSON.h>
#include "UpdatePolicy.h"
#include "UpdateExperience.h"
#include "RecoveryLayout.h"
#include "MaintenancePolicy.h"
#include "BuildClock.h"
#include "ClockPolicy.h"
#include <sys/time.h>

// Recovery is a separate application: never link this sketch into the panel.
// No eFuse writes, no partition-table writes and no TLS verification bypass.
HardwareSerial display(2);
Preferences settings;
const char *REPO="ElidioPeirao/eprojects-drive";
constexpr uint16_t BG=2146, FG=65535, CARD=4291, BORDER=12777, MUTED=35986;
uint16_t ORANGE=64448;unsigned uiTheme=0;
String failure, input, chosenSsid;
enum Screen {Home,Networks,Keyboard,Versions,Summary,Progress,Error,Done};
Screen screen=Home;
int listOffset=0, networks=0, releaseCount=0, keyPage=0;
struct Release {String tag, manifest, firmware, hmi;};
Release releases[10];
struct Payload {String url,hash;uint32_t size=0;};
struct Job {String version;uint32_t uiVersion=0,uiSignature=0;Payload firmware,hmi,maintenance;bool hasMaintenance=false;};
Job job;
SdPolicy::Plan plan={true,true};
bool mounted=false, working=false,recoveryConsoleReady=false;
void usb();
uint32_t lastProgress=0;
String pendingManifest,progressMessage;
SdExperience::Estimate timing={};
bool passwordVisible=false,networkSelectionRequested=false;
int pressedKey=-1;uint32_t keyHighlightUntil=0;
void showNetworks();void keyboardInput();void keyboardKeys();

extern bool nativeUi;
void nVisible(const char*,bool);
void nText(const char*,String);
void cmd(const String&s){display.print(s);display.write(255);display.write(255);display.write(255);}
String clean(String s){String out;unsigned count=0;for(unsigned i=0;i<s.length()&&count<70;++i){char c=s[i];if(c>=32&&c<127){if(c=='"'||c=='\\')out+='\\';out+=c;++count;}}return out;}
void roundBox(int x,int y,int w,int h,uint16_t color,int radius=6){if(w<=0||h<=0)return;int r=min(radius,min(w,h)/2);cmd("fill "+String(x+r)+","+String(y)+","+String(w-2*r)+","+String(h)+","+String(color));cmd("fill "+String(x)+","+String(y+r)+","+String(w)+","+String(h-2*r)+","+String(color));for(int cx:{x+r,x+w-r-1})for(int cy:{y+r,y+h-r-1})cmd("cirs "+String(cx)+","+String(cy)+","+String(r)+","+String(color));}
void boxText(int x,int y,int w,int h,String text,uint16_t color,uint16_t background,unsigned font=0,unsigned align=0){cmd("xstr "+String(x)+","+String(y)+","+String(w)+","+String(h)+","+String(font)+","+String(color)+","+String(background)+","+String(align)+",1,1,\""+clean(text)+"\"");}
void label(int x,int y,int w,int h,String text,uint16_t color=FG){boxText(x,y,w,h,text,color,BG);}
void button(int x,int y,int w,int h,String text){if(nativeUi&&screen==Progress&&text=="Trocar rede"){nText("tEta","");nVisible("pChange",true);return;}bool primary=text=="Conectar"||text=="Atualizar agora"||text=="Buscar atualizacoes"||text=="Confirmar e reiniciar";uint16_t bg=primary?ORANGE:CARD;roundBox(x,y,w,h,bg);boxText(x+6,y,w-12,h,text,primary?BG:FG,bg,0,1);}
void header(String title){pressedKey=-1;keyHighlightUntil=0;cmd("cls "+String(BG));cmd("pic 12,8,"+String(976+uiTheme));boxText(46,5,408,32,title,FG,BG,1);cmd("line 12,43,467,43,"+String(BORDER));}
void wifiIcon(int x,int y,int bars){for(int b=0;b<4;b++){int h=5+b*4;cmd("fill "+String(x+b*6)+","+String(y+17-h)+",4,"+String(h)+","+String(b<bars?ORANGE:BORDER));}}
void drawListRow(unsigned row,String title,String hint,bool radio=false,int bars=0,bool locked=false){auto r=RecoveryLayout::row(row);roundBox(r.x,r.y,r.w,r.h,CARD);if(radio)wifiIcon(24,r.y+9,bars);else boxText(24,r.y+1,24,34,"v",ORANGE,CARD,0,1);if(title.length()>34)title=title.substring(0,31)+"...";boxText(58,r.y+1,306,34,title,FG,CARD);if(hint.length())boxText(361,r.y+1,73,34,hint,MUTED,CARD,0,1);if(locked){cmd("cir 443,"+String(r.y+14)+",3,"+String(MUTED));cmd("draw 438,"+String(r.y+15)+",448,"+String(r.y+23)+","+String(MUTED));}else boxText(439,r.y+1,20,34,">",MUTED,CARD,0,1);}
String userMessage(const String&message){
 if(message.indexOf("horario")>=0)return "Wi-Fi conectado. Nao foi possivel preparar o relogio seguro.";
 if(message.indexOf("HTTPS")>=0)return "Wi-Fi conectado. Falha no acesso seguro ao servidor.";
 if(message.indexOf("Wi-Fi")>=0||message.indexOf("WiFi")>=0)return "Nao conectou a rede. Confira a senha ou troque de rede.";
 if(message.indexOf("Token")>=0||message.indexOf("token")>=0||message.indexOf("permissao")>=0)return "Servico de atualizacoes indisponivel. Contate o suporte.";
 if(message.indexOf("compativel")>=0)return "Esta versao nao e compativel com o aparelho.";
 return "Nao foi possivel concluir. Tente novamente ou contate o suporte.";
}
String durationText(uint32_t seconds){uint32_t minutes=(seconds+59)/60;if(!minutes)return "Sem atualizacao necessaria";if(minutes<60)return String(minutes)+" min";return String(minutes/60)+" h "+String(minutes%60)+" min";}
#include "NativeUi.h"

void showError(String message){if(networkSelectionRequested){networkSelectionRequested=false;showNetworks();return;}failure=message;Serial.println("OTA ERRO: "+message);if(nativeUi){nError(message);return;}screen=Error;header("Atualizacao interrompida");label(16,55,448,96,userMessage(message));label(16,160,448,46,"O sistema de recuperacao permanece disponivel.");button(12,270,220,40,"Tentar novamente");if(SdPolicy::canExit((SdPolicy::Phase)settings.getUChar("phase",0)))button(244,270,224,40,"Voltar ao painel");if(settings.getUChar("phase",0)==0||settings.getUChar("phase",0)==5)button(12,220,456,36,"Trocar rede");}
void progress(String message,uint32_t got=0,uint32_t total=0){
 if(nativeUi){nProgress(message,got,total);return;}
 uint32_t now=millis();if(got&&now-lastProgress<350&&got<total)return;lastProgress=now;bool redraw=screen!=Progress||progressMessage!=message;screen=Progress;
 if(redraw){progressMessage=message;header("Atualizando o DRIVE");roundBox(12,66,456,146,CARD);boxText(28,80,284,64,message,FG,CARD);label(16,227,448,28,"Mantenha o aparelho ligado.",MUTED);if(timing.total){roundBox(12,266,456,42,CARD);boxText(22,270,436,34,"Tempo estimado: "+durationText(timing.total),MUTED,CARD,0,1);}}
 if(total){unsigned pct=min(100U,(unsigned)((uint64_t)got*100/total));boxText(318,82,136,70,String(pct)+"%",ORANGE,CARD,2,1);roundBox(28,176,424,9,BORDER,4);if(pct)roundBox(28,176,424*pct/100,9,ORANGE,4);}
}
void summary(){if(nativeUi){nSummary();return;}screen=Summary;header("Confirmar atualizacao");label(16,52,448,22,"Versao "+job.version,MUTED);roundBox(12,84,456,60,CARD);boxText(26,91,428,42,(plan.firmware||plan.maintenance)&&plan.hmi?"Sistema + Tela":(plan.firmware||plan.maintenance)?"Somente o sistema":"Somente a tela",FG,CARD,1,1);roundBox(12,155,456,74,CARD);boxText(26,159,428,24,"TEMPO ESTIMADO TOTAL",MUTED,CARD,0,1);boxText(26,185,428,34,durationText(timing.total),ORANGE,CARD,1,1);label(16,235,448,24,"A duracao pode variar com a conexao.",MUTED);button(12,270,220,40,"Voltar");button(244,270,224,40,"Atualizar agora");}
void completed(bool already=false){if(nativeUi){nDone(already);return;}screen=Done;header(already?"Tudo atualizado":"Atualizacao concluida");roundBox(12,74,456,146,CARD);boxText(28,88,424,42,already?"Seu DRIVE esta atualizado":"Pronto para continuar",ORANGE,CARD,1,1);boxText(28,143,424,52,already?"Sistema e tela ja estao na versao escolhida.":"A atualizacao foi concluida. Confirme para reiniciar.",FG,CARD,0,1);button(12,270,456,40,already?"Voltar ao painel":"Confirmar e reiniciar");}
const char*str(cJSON*j,const char*k){auto*v=cJSON_GetObjectItemCaseSensitive(j,k);return cJSON_IsString(v)?v->valuestring:"";}
uint32_t number(cJSON*j,const char*k){auto*v=cJSON_GetObjectItemCaseSensitive(j,k);return cJSON_IsNumber(v)&&v->valuedouble>=0&&v->valuedouble<=UINT32_MAX?(uint32_t)v->valuedouble:0;}
bool phase(uint8_t p){return settings.putUChar("phase",p)==1;}
bool githubUrl(const String&url){String prefix="https://api.github.com/repos/"+String(REPO)+"/releases/assets/";if(!url.startsWith(prefix)||url.length()==prefix.length())return false;for(unsigned i=prefix.length();i<url.length();++i)if(url[i]<'0'||url[i]>'9')return false;return true;}
bool signedUrl(const String&url){return url.startsWith("https://release-assets.githubusercontent.com/")||url.startsWith("https://objects.githubusercontent.com/");}
struct Http {
 esp_http_client_handle_t handle=nullptr;
 String location,serverDate;
 static esp_err_t event(esp_http_client_event_t*e){if(e->event_id==HTTP_EVENT_ON_HEADER&&e->header_key&&e->header_value){auto*self=static_cast<Http*>(e->user_data);if(!strcasecmp(e->header_key,"Location"))self->location=e->header_value;else if(!strcasecmp(e->header_key,"Date"))self->serverDate=e->header_value;}return ESP_OK;}
 ~Http(){if(handle){esp_http_client_close(handle);esp_http_client_cleanup(handle);}}
 bool open(String url){
  String token=settings.getString("token","");
  for(unsigned redirects=0;redirects<4;++redirects){
   bool api=url.startsWith("https://api.github.com/");
   if(!api&&!signedUrl(url)){failure="Endereco de download nao permitido.";return false;}
   location="";serverDate="";esp_http_client_config_t config={};config.url=url.c_str();config.timeout_ms=20000;config.crt_bundle_attach=esp_crt_bundle_attach;config.disable_auto_redirect=true;config.buffer_size=2048;config.event_handler=event;config.user_data=this;
   handle=esp_http_client_init(&config);if(!handle){failure="Sem memoria para HTTPS.";return false;}
   esp_http_client_set_header(handle,"User-Agent","DRIVE-Recovery/3.1.3");
   if(api){if(token.isEmpty()){failure="Cadastre o token pelo USB.";return false;}String auth="Bearer "+token;esp_http_client_set_header(handle,"Authorization",auth.c_str());esp_http_client_set_header(handle,"Accept",githubUrl(url)?"application/octet-stream":"application/vnd.github+json");esp_http_client_set_header(handle,"X-GitHub-Api-Version","2022-11-28");}
   esp_err_t opened=esp_http_client_open(handle,0);if(opened!=ESP_OK){int tls=0,flags=0;esp_http_client_get_and_clear_last_tls_error(handle,&tls,&flags);Serial.printf("OTA HTTPS erro=%d TLS=%d flags=%d UTC=%lld\n",opened,tls,flags,(long long)time(nullptr));failure="Falha HTTPS ao acessar o servidor.";return false;}
   esp_http_client_fetch_headers(handle);uint32_t verifiedTime=0;if(ClockPolicy::serverDate(serverDate.c_str(),BUILD_UTC_EPOCH,verifiedTime)){struct timeval tv={};tv.tv_sec=verifiedTime;settimeofday(&tv,nullptr);uint32_t saved=settings.getUInt("tlsTime",0);if(verifiedTime>saved&&verifiedTime-saved>=300)settings.putUInt("tlsTime",verifiedTime);}int status=esp_http_client_get_status_code(handle);
   if(status==200)return true;
   if(status==301||status==302||status==303||status==307||status==308){String next=location;esp_http_client_close(handle);esp_http_client_cleanup(handle);handle=nullptr;if(!signedUrl(next)){failure="Redirecionamento GitHub nao permitido.";return false;}url=next;continue;}
   failure=status==401||status==403?"Token expirado, sem permissao ou limite GitHub.":status==404?"Repositorio/arquivo privado indisponivel.":"GitHub HTTP "+String(status);return false;
  }failure="Excesso de redirecionamentos.";return false;
 }
};
bool getJson(const String&url,String&body,size_t limit){Http h;if(!h.open(url))return false;char chunk[1024];body="";while(true){usb();int n=esp_http_client_read(h.handle,chunk,sizeof(chunk));if(n<0){failure="Download interrompido.";return false;}if(!n)break;if(body.length()+n>limit){failure="Resposta maior que o limite.";return false;}body.concat(chunk,n);delay(1);}return esp_http_client_is_complete_data_received(h.handle);}
bool verify(const char*path,const Payload&p){File f=SD.open(path,FILE_READ);if(!f||f.size()!=p.size)return false;mbedtls_sha256_context ctx;mbedtls_sha256_init(&ctx);mbedtls_sha256_starts(&ctx,0);uint8_t b[2048],hash[32];size_t remaining=p.size;while(remaining){size_t n=f.read(b,min(remaining,sizeof(b)));if(!n){mbedtls_sha256_free(&ctx);return false;}mbedtls_sha256_update(&ctx,b,n);remaining-=n;delay(1);}mbedtls_sha256_finish(&ctx,hash);mbedtls_sha256_free(&ctx);char hex[65];for(unsigned i=0;i<32;i++)sprintf(hex+2*i,"%02x",hash[i]);hex[64]=0;return p.hash==hex;}
bool firmwareMatches(const Payload&p){
 auto*part=esp_partition_find_first(ESP_PARTITION_TYPE_APP,ESP_PARTITION_SUBTYPE_APP_OTA_0,"drive");
 if(!part||part->address!=0x150000||p.size>part->size)return false;
 mbedtls_sha256_context ctx;mbedtls_sha256_init(&ctx);mbedtls_sha256_starts(&ctx,0);uint8_t b[2048],hash[32];
 for(uint32_t offset=0;offset<p.size;){size_t n=min((uint32_t)sizeof(b),p.size-offset);if(esp_partition_read(part,offset,b,n)!=ESP_OK){mbedtls_sha256_free(&ctx);return false;}mbedtls_sha256_update(&ctx,b,n);offset+=n;delay(1);}
 mbedtls_sha256_finish(&ctx,hash);mbedtls_sha256_free(&ctx);char hex[65];for(unsigned i=0;i<32;i++)sprintf(hex+2*i,"%02x",hash[i]);hex[64]=0;return p.hash==hex;
}
bool displayValue(const char*name,uint32_t&value){
 display.flush();while(display.available())display.read();cmd(String("get ")+name);uint8_t packet[8];unsigned used=0;uint32_t start=millis();
 while(millis()-start<900){usb();while(display.available()){uint8_t b=display.read();if(!used){if(b!=0x71)continue;packet[used++]=b;continue;}packet[used++]=b;if(used==8){if(packet[5]==255&&packet[6]==255&&packet[7]==255){value=(uint32_t)packet[1]|((uint32_t)packet[2]<<8)|((uint32_t)packet[3]<<16)|((uint32_t)packet[4]<<24);return true;}used=0;}}delay(1);}return false;
}
bool readPlan(){if(!settings.getBool("planOk",false))return false;plan={settings.getBool("needFw",true),settings.getBool("needHmi",true),settings.getBool("needMaint",false)};return true;}
bool savePlan(){return settings.putBool("planOk",false)==1&&settings.putBool("needFw",plan.firmware)==1&&settings.putBool("needHmi",plan.hmi)==1&&settings.putBool("needMaint",plan.maintenance)==1&&settings.putBool("mReady",false)==1&&settings.putBool("planOk",true)==1;}
bool download(const char*finalPath,const Payload&p,String name){
 if(verify(finalPath,p))return true;
 uint32_t downloadAt=millis();
 if(SD.totalBytes()-SD.usedBytes()<p.size+65536){failure="Sem espaco livre no cartao.";return false;}
 String temporary=String(finalPath)+".part";SD.remove(temporary);Http h;if(!h.open(p.url))return false;
 File f=SD.open(temporary,FILE_WRITE);if(!f){failure="Nao foi possivel criar arquivo no SD.";return false;}uint8_t b[2048];uint32_t count=0;
 while(count<p.size){int n=esp_http_client_read(h.handle,(char*)b,min((uint32_t)sizeof(b),p.size-count));if(n<=0){f.close();failure="Download incompleto. Tente novamente.";return false;}if(f.write(b,n)!=(size_t)n){f.close();failure="Falha ao gravar no cartao.";return false;}count+=n;progress(name,count,p.size);delay(1);}
 char extra;int tail=esp_http_client_read(h.handle,&extra,1);f.flush();f.close();if(tail!=0||!verify(temporary.c_str(),p)){failure="Tamanho ou SHA-256 incorreto.";return false;}
 SD.remove(finalPath);if(!SD.rename(temporary,finalPath)){failure="Falha finalizando arquivo no SD.";return false;}uint32_t elapsed=millis()-downloadAt;if(elapsed>1000)settings.putUInt("netRate",(uint32_t)min((uint64_t)2097152,max((uint64_t)4096,(uint64_t)p.size*1000/elapsed)));return true;
}
bool parsePayload(cJSON*root,const char*key,Payload&out){auto*v=cJSON_GetObjectItemCaseSensitive(root,key);out.url=str(v,"url");out.hash=str(v,"sha256");out.size=number(v,"size");return githubUrl(out.url)&&SdPolicy::hashText(out.hash.c_str());}
bool decodeJob(String json){job=Job();cJSON*r=cJSON_Parse(json.c_str());if(!r){failure="Manifesto invalido.";return false;}String format=str(r,"format");job.uiVersion=number(r,"uiVersion");job.uiSignature=number(r,"uiSignature");job.hasMaintenance=cJSON_GetObjectItem(r,"maintenance")!=nullptr;bool maintenanceOk=!job.hasMaintenance||(format=="drive-sd-update-v2"&&number(r,"maintenanceProtocol")==1&&job.uiVersion>=3000&&parsePayload(r,"maintenance",job.maintenance)&&MaintenancePolicy::sizeOk(job.maintenance.size));bool ok=(format=="drive-sd-update-v1"||format=="drive-sd-update-v2")&&String(str(r,"target"))=="esp32-classic-recovery-v1"&&String(str(r,"nextion"))=="NX4832T035_011"&&job.uiVersion>=2100&&job.uiSignature>0&&parsePayload(r,"firmware",job.firmware)&&parsePayload(r,"ihm",job.hmi)&&SdPolicy::sizeAllowed(job.firmware.size,job.hmi.size)&&maintenanceOk;job.version=str(r,"version");ok=ok&&SdExperience::supported(job.version.c_str());cJSON_Delete(r);if(!ok)failure="Pacote incompativel com este aparelho.";return ok;}

bool loadJob(){File f=SD.open("/drive-update/job.json");if(!f||f.size()>8192){failure="Manifesto de recuperacao ausente/invalido.";return false;}String s=f.readString();return decodeJob(s);}
bool storeJob(String json){File f=SD.open("/drive-update/job.tmp",FILE_WRITE);if(!f)return false;bool ok=f.print(json)==json.length();f.flush();f.close();if(!ok)return false;SD.remove("/drive-update/job.json");return SD.rename("/drive-update/job.tmp","/drive-update/job.json");}
bool connectWifi(){
 String ssid=settings.getString("ssid",""),password=settings.getString("wifi","");if(ssid.isEmpty()){failure="Selecione uma rede Wi-Fi.";return false;}
 RecoveryLayout::TouchReader touches;auto cancelled=[&](){usb();int x=0,y=0;bool down=false;while(display.available())if(touches.feed(display.read(),x,y,down)&&!down&&RecoveryLayout::hit(RecoveryLayout::ChangeNetwork,x,y)){networkSelectionRequested=true;failure="Conexao cancelada pelo usuario.";WiFi.disconnect(false,false);return true;}return false;};
 auto changeButton=[&](){auto r=RecoveryLayout::ChangeNetwork;button(r.x,r.y,r.w,r.h,"Trocar rede");};
 WiFi.setAutoReconnect(false);WiFi.disconnect(false,false);WiFi.mode(WIFI_STA);progress("Conectando ao Wi-Fi...");changeButton();WiFi.begin(ssid.c_str(),password.c_str());uint32_t start=millis();
 while(WiFi.status()!=WL_CONNECTED&&millis()-start<20000){if(cancelled()){password="";return false;}delay(50);}password="";
 if(WiFi.status()!=WL_CONNECTED){WiFi.disconnect(false,false);failure="Wi-Fi nao conectou. Confira a senha.";return false;}
 progress("Preparando conexao...");changeButton();configTime(0,0,"pool.ntp.org","time.google.com","time.cloudflare.com");start=millis();while(!ClockPolicy::usable(time(nullptr),BUILD_UTC_EPOCH)&&millis()-start<8000){if(cancelled())return false;delay(50);}if(!ClockPolicy::usable(time(nullptr),BUILD_UTC_EPOCH)){uint32_t seed=ClockPolicy::seed(BUILD_UTC_EPOCH,settings.getUInt("tlsTime",0));if(!seed){failure="Nao foi possivel preparar o horario seguro.";return false;}struct timeval tv={};tv.tv_sec=seed;settimeofday(&tv,nullptr);Serial.println("OTA HORARIO: referencia local; certificados TLS continuam validados.");}return true;
}
void home(){if(nativeUi){nHome();return;}screen=Home;header("Atualizacoes");label(16,57,448,24,"Seu DRIVE, sempre atualizado.",MUTED);roundBox(12,92,456,62,CARD);boxText(26,100,428,44,settings.getString("token","").length()?"Escolha a versao para continuar.":"Servico indisponivel. Contate o suporte.",FG,CARD);button(12,174,456,42,"Buscar atualizacoes");button(12,224,456,38,"Trocar rede");button(12,270,456,38,"Voltar ao painel");}
void networksPage(){if(nativeUi){nNetworks();return;}screen=Networks;header("Conexao Wi-Fi");label(16,50,355,22,"Selecione a rede para continuar",MUTED);label(395,50,73,22,"2.4 GHz",ORANGE);for(unsigned row=0;row<RecoveryLayout::Rows&&listOffset+(int)row<networks;++row){int i=listOffset+row,rssi=WiFi.RSSI(i);int bars=rssi>=-55?4:rssi>=-67?3:rssi>=-78?2:1;drawListRow(row,WiFi.SSID(i).length()?WiFi.SSID(i):"Rede oculta","",true,bars,WiFi.encryptionType(i)!=WIFI_AUTH_OPEN);}if(networks<=0)label(20,104,440,96,"Nenhuma rede encontrada. Tente buscar novamente.",MUTED);button(12,270,220,40,"Voltar");button(244,270,224,40,networks>0?"Mais redes":"Buscar novamente");}
void showNetworks(){WiFi.setAutoReconnect(false);WiFi.disconnect(false,false);WiFi.scanDelete();progress("Procurando redes Wi-Fi...");networks=WiFi.scanNetworks();listOffset=0;networksPage();}
void paintKey(unsigned n,bool active=false){if(nativeUi)return;auto r=RecoveryLayout::key(n);uint16_t bg=active?ORANGE:CARD;roundBox(r.x,r.y,r.w,r.h,bg,5);boxText(r.x+5,r.y+2,r.w-10,r.h-4,String(RecoveryLayout::character(keyPage,n)),active?BG:FG,bg,1,1);}
void keyboardInput(){if(nativeUi){nInput();return;}cmd("fill 20,78,342,26,"+String(CARD));String shown;if(passwordVisible)shown=input;else for(unsigned i=0;i<input.length();i++)shown+='*';if(shown.length()>27)shown=shown.substring(shown.length()-27);boxText(22,78,334,26,shown,FG,CARD,1);label(393,48,75,22,String(input.length())+"/63",MUTED);auto r=RecoveryLayout::Show;roundBox(r.x,r.y,r.w,r.h,CARD,5);boxText(r.x+5,r.y+2,r.w-10,r.h-4,passwordVisible?"Ocultar":"Mostrar",ORANGE,CARD,0,1);}
void keyboardKeys(){if(nativeUi){nKeys();return;}cmd("fill 12,114,456,164,"+String(BG));for(unsigned n=0;n<RecoveryLayout::Keys;++n)paintKey(n);auto control=[&](RecoveryLayout::Rect r,String text,bool active=false){uint16_t bg=active?ORANGE:CARD;roundBox(r.x,r.y,r.w,r.h,bg,5);boxText(r.x+5,r.y+2,r.w-10,r.h-4,text,active?BG:FG,bg,0,1);};control(RecoveryLayout::Shift,keyPage<2?(keyPage==1?"abc":"ABC"):"#+=",keyPage==1);control(RecoveryLayout::Erase,"Apagar");control(RecoveryLayout::Symbols,keyPage<2?"123 #+":keyPage==2?"Mais #+":"ABC");control(RecoveryLayout::Space,"Espaco");control(RecoveryLayout::Clear,"Limpar");}
void keyboard(){if(nativeUi){nKeyboard();return;}screen=Keyboard;header("Senha do Wi-Fi");String caption=chosenSsid;if(caption.length()>34)caption=caption.substring(0,31)+"...";label(16,48,374,22,caption,MUTED);roundBox(12,74,456,34,CARD);keyboardInput();keyboardKeys();auto a=RecoveryLayout::Cancel,b=RecoveryLayout::Connect;button(a.x,a.y,a.w,a.h,"Cancelar");button(b.x,b.y,b.w,b.h,"Conectar");}
void keyboardTap(int x,int y){int a=RecoveryLayout::action(x,y);if(a<0)return;if(a<(int)RecoveryLayout::Keys){if(input.length()<63)input+=RecoveryLayout::character(keyPage,a);paintKey(a,true);pressedKey=a;keyHighlightUntil=millis()+100;keyboardInput();return;}if(a==RecoveryLayout::ToggleCase){keyPage=keyPage==0?1:keyPage==1?0:keyPage==2?3:2;keyboardKeys();}else if(a==RecoveryLayout::ToggleSymbols){keyPage=keyPage<2?2:keyPage==2?3:0;keyboardKeys();}else if(a==RecoveryLayout::Backspace){if(input.length())input.remove(input.length()-1);keyboardInput();}else if(a==RecoveryLayout::InsertSpace){if(input.length()<63)input+=' ';keyboardInput();}else if(a==RecoveryLayout::ClearInput){input="";keyboardInput();}else if(a==RecoveryLayout::ToggleVisible){passwordVisible=!passwordVisible;keyboardInput();}else if(a==RecoveryLayout::CancelInput){input="";passwordVisible=false;networksPage();}else if(a==RecoveryLayout::ConnectWifi){if(settings.putString("ssid",chosenSsid)!=chosenSsid.length()||settings.putString("wifi",input)!=input.length()){showError("Falha salvando rede.");return;}input="";passwordVisible=false;if(settings.getUChar("phase",0)==5){recover();return;}if(!connectWifi()||!fetchVersions())showError(failure);}}
void versions(){if(nativeUi){nVersions();return;}screen=Versions;header("Atualizar o DRIVE");label(16,50,450,22,"Selecione uma versao",MUTED);for(unsigned row=0;row<RecoveryLayout::Rows&&listOffset+(int)row<releaseCount;++row){int i=listOffset+row;drawListRow(row,releases[i].tag,SdExperience::same(releases[i].tag.c_str(),settings.getString("fwVersion","").c_str())?"Atual":"");}if(!releaseCount)label(20,104,440,96,"Nenhuma atualizacao disponivel no momento.",MUTED);button(12,270,220,40,"Voltar");button(244,270,224,40,releaseCount>4?"Mais versoes":"Buscar novamente");}
bool fetchVersions(){
 progress("Buscando versoes disponiveis...");releaseCount=0;
 for(unsigned page=1;page<=3&&releaseCount<10;++page){String body;if(!getJson("https://api.github.com/repos/"+String(REPO)+"/releases?per_page=5&page="+String(page),body,90000))return false;cJSON*root=cJSON_Parse(body.c_str());body="";if(!cJSON_IsArray(root)){cJSON_Delete(root);failure="Lista de versoes invalida.";return false;}int count=cJSON_GetArraySize(root);cJSON*r=nullptr;cJSON_ArrayForEach(r,root){if(releaseCount>=10)break;if(cJSON_IsTrue(cJSON_GetObjectItem(r,"draft"))||cJSON_IsTrue(cJSON_GetObjectItem(r,"prerelease")))continue;Release release;release.tag=str(r,"tag_name");if(!SdExperience::supported(release.tag.c_str()))continue;cJSON*a=nullptr;cJSON_ArrayForEach(a,cJSON_GetObjectItem(r,"assets")){String name=str(a,"name");if(name=="drive-ota.json")release.manifest=str(a,"url");}if(githubUrl(release.manifest))releases[releaseCount++]=release;}cJSON_Delete(root);if(count<5)break;}
 listOffset=0;versions();return true;
}
bool ack(uint32_t timeout){uint32_t at=millis();while(millis()-at<timeout){while(display.available()){int b=display.read();if(b==0x05)return true;if(b==0x08)return false;}delay(1);}return false;}
bool installHmi(){
 // Every retry starts at byte zero. No assumption about a partially flashed UI.
 File f=SD.open("/drive-update/display.tft");if(!f)return false;
 cmd("sendxy=0");display.flush();delay(50);while(display.available())display.read();cmd("whmi-wri "+String(job.hmi.size)+",115200,0");display.flush();if(!ack(3000)){cmd("sendxy=1");failure="Nextion nao confirmou inicio. Reinicie tambem a tela e tente novamente.";return false;}
 uint8_t b[1024];uint32_t count=0;
 while(count<job.hmi.size){uint32_t block=min((uint32_t)4096,job.hmi.size-count);for(uint32_t sent=0;sent<block;){size_t n=f.read(b,min((uint32_t)sizeof(b),block-sent));if(!n||display.write(b,n)!=n){failure="Falha lendo/enviando TFT do cartao.";return false;}sent+=n;}display.flush();if(!ack(5000)){failure="Nextion nao confirmou bloco. Desligue e ligue o aparelho para recuperar.";return false;}count+=block;Serial.printf("IHM %lu/%lu\n",(unsigned long)count,(unsigned long)job.hmi.size);delay(1);}
 delay(2000);cmd("bkcmd=0");cmd("tm0.en=0");cmd("tsw 255,0");cmd("sendxy=1");return true;
}
bool installEsp(){
 auto*target=esp_partition_find_first(ESP_PARTITION_TYPE_APP,ESP_PARTITION_SUBTYPE_APP_OTA_0,"drive");if(!target||target->address!=0x150000||job.firmware.size>target->size){failure="Particoes incorretas. Instalacao inicial requer USB.";return false;}
 esp_ota_handle_t ota=0;if(esp_ota_begin(target,job.firmware.size,&ota)!=ESP_OK){failure="Nao foi possivel iniciar gravacao do painel.";return false;}File f=SD.open("/drive-update/firmware.bin");uint8_t b[2048];uint32_t count=0;
 while(count<job.firmware.size){size_t n=f.read(b,min((uint32_t)sizeof(b),job.firmware.size-count));if(!n||esp_ota_write(ota,b,n)!=ESP_OK){esp_ota_abort(ota);failure="Falha gravando firmware. Recuperador preservado.";return false;}count+=n;delay(1);}
 if(esp_ota_end(ota)!=ESP_OK){failure="Firmware recusado pela verificacao do ESP.";return false;}return true;
}
bool maintenanceMatches(){if(!job.hasMaintenance)return true;auto*p=esp_ota_get_running_partition();if(!p||job.maintenance.size>p->size)return false;mbedtls_sha256_context c;mbedtls_sha256_init(&c);mbedtls_sha256_starts(&c,0);uint8_t b[2048],hash[32];for(uint32_t at=0;at<job.maintenance.size;){size_t n=min((uint32_t)sizeof(b),job.maintenance.size-at);if(esp_partition_read(p,at,b,n)!=ESP_OK){mbedtls_sha256_free(&c);return false;}mbedtls_sha256_update(&c,b,n);at+=n;delay(1);}mbedtls_sha256_finish(&c,hash);mbedtls_sha256_free(&c);char hex[65];for(int i=0;i<32;i++)sprintf(hex+2*i,"%02x",hash[i]);hex[64]=0;return job.maintenance.hash==hex;}
bool mainHasInstaller(){auto*p=esp_partition_find_first(ESP_PARTITION_TYPE_APP,ESP_PARTITION_SUBTYPE_APP_OTA_0,"drive");if(!p)return false;const char marker[]="DRIVE-MAINTENANCE-INSTALLER-V1";uint8_t b[2048];unsigned matched=0;for(uint32_t at=0;at<job.firmware.size;){size_t n=min((uint32_t)sizeof(b),job.firmware.size-at);if(esp_partition_read(p,at,b,n)!=ESP_OK)return false;for(size_t i=0;i<n;i++){if(b[i]==marker[matched]){if(++matched==sizeof(marker)-1)return true;}else matched=b[i]==marker[0]?1:0;}at+=n;delay(1);}return false;}
bool handoffMaintenance(){uint32_t version=0,signature=0;auto*p=esp_partition_find_first(ESP_PARTITION_TYPE_APP,ESP_PARTITION_SUBTYPE_APP_OTA_0,"drive");if(!job.hasMaintenance||!verify("/drive-update/maintenance.bin",job.maintenance)||!firmwareMatches(job.firmware)||!mainHasInstaller()||!displayValue("ui",version)||!displayValue("uisig",signature)||version!=job.uiVersion||signature!=job.uiSignature){failure="Firmware/tela nao confirmados. Finalizacao nao iniciada.";return false;}if(settings.putBool("mReady",false)!=1||settings.putUInt("mSize",job.maintenance.size)!=4||settings.putString("mHash",job.maintenance.hash)!=job.maintenance.hash.length()||settings.putBool("mReady",true)!=1||!phase(SdPolicy::InstallingMaintenance)){failure="Falha registrando finalizacao.";return false;}if(!p||esp_ota_set_boot_partition(p)!=ESP_OK){failure="Falha iniciando finalizacao pelo firmware.";return false;}progress("Finalizando atualizacao do sistema...");Serial.flush();delay(100);ESP.restart();return true;}
void startPanel(){if(!SdPolicy::canExit((SdPolicy::Phase)settings.getUChar("phase",0))){showError("Instalacao pendente. Recupere antes de abrir o painel.");return;}auto*p=esp_partition_find_first(ESP_PARTITION_TYPE_APP,ESP_PARTITION_SUBTYPE_APP_OTA_0,"drive");esp_app_desc_t desc;if(!p||esp_ota_get_partition_description(p,&desc)!=ESP_OK||esp_ota_set_boot_partition(p)!=ESP_OK){showError("Painel ausente. Conclua a instalacao.");return;}Preferences panel;panel.begin("ep-bt",false);bool saved=panel.putBool("nxpermit",false)==1; saved=(panel.putBool("nxbridge",false)==1)&&saved;saved=(panel.putBool("nxconfirm",false)==1)&&saved;saved=(panel.putBool("resume_bt",true)==1)&&saved;panel.end();if(!saved||!phase(SdPolicy::Idle)){showError("Falha finalizando registro da atualizacao.");return;}cmd("sendxy=0");ESP.restart();}
void recover(){
 working=true;uint8_t stage=settings.getUChar("phase",0);
 if(!SdPolicy::knownPhase(stage)){working=false;showError("Registro de atualizacao invalido. Recuperacao por USB necessaria.");return;}
 if(!mounted||!loadJob()){working=false;showError(mounted?failure:"Insira o cartao da atualizacao e tente novamente.");return;}
 if(!readPlan()){working=false;showError("Plano de instalacao ausente. Recupere pelo USB.");return;}
 if(stage==SdPolicy::MaintenanceWritten){if(!job.hasMaintenance||!maintenanceMatches()||!phase(SdPolicy::Complete)){working=false;showError("Atualizador novo nao confirmou a gravacao.");return;}working=false;completed();return;}
 if(stage==SdPolicy::InstallingMaintenance){if(!handoffMaintenance()){working=false;showError(failure);}return;}
 if(stage==5){if(!connectWifi()||(plan.firmware&&!download("/drive-update/firmware.bin",job.firmware,"Baixando atualizacao do sistema"))||(plan.hmi&&!download("/drive-update/display.tft",job.hmi,"Baixando atualizacao da tela"))||(plan.maintenance&&!download("/drive-update/maintenance.bin",job.maintenance,"Baixando componentes do sistema"))||!phase(SdPolicy::Downloaded)){working=false;showError(failure);return;}}
 // All payloads must be intact before either device is changed, including retries.
 progress("Verificando a atualizacao...");
 if((plan.firmware&&!verify("/drive-update/firmware.bin",job.firmware))||(plan.hmi&&!verify("/drive-update/display.tft",job.hmi))||(plan.maintenance&&!verify("/drive-update/maintenance.bin",job.maintenance))){working=false;showError("Arquivo ausente ou corrompido. Preserve o cartao e recupere os arquivos.");return;}
 stage=settings.getUChar("phase",0);
 if(stage==SdPolicy::Downloaded||stage==SdPolicy::InstallingHmi){
  if(plan.hmi){if(!phase(SdPolicy::InstallingHmi)||!installHmi()){working=false;showError(failure);return;}uint32_t version=0,signature=0;if(!displayValue("ui",version)||!displayValue("uisig",signature)||version!=job.uiVersion||signature!=job.uiSignature){working=false;showError("A IHM instalada nao confirmou sua identidade.");return;}nativeUi=(version==3000&&signature==142362082)||(version==3001&&signature==142362083)||(version==3002&&signature==142362084)||(version==3003&&signature==142362085);if(settings.putString("hmiSha",job.hmi.hash)!=job.hmi.hash.length()||settings.putUInt("hmiSig",signature)!=4){working=false;showError("Falha registrando identidade da IHM.");return;}}
  if(!phase(SdPolicy::InstallingEsp)){working=false;showError("Falha salvando etapa de instalacao.");return;}
 }
 if(settings.getUChar("phase",0)==SdPolicy::InstallingEsp){if(plan.firmware&&!installEsp()){working=false;showError(failure);return;}if(plan.maintenance){if(!handoffMaintenance()){working=false;showError(failure);}return;}if(!phase(SdPolicy::Complete)){working=false;showError("Falha confirmando instalacao.");return;}}
 working=false;completed();
}
void chooseRelease(unsigned index){
 if(index>=(unsigned)releaseCount)return;String body;progress("Comparando firmware e interface...");if(!getJson(releases[index].manifest,body,8192)||!decodeJob(body)){showError(failure);return;}
 uint32_t observedVersion=0,observedSignature=0;bool known=displayValue("ui",observedVersion)&&displayValue("uisig",observedSignature);
 String knownHash=settings.getString("hmiSha","");bool hashDiff=known&&settings.getUInt("hmiSig",0)==observedSignature&&knownHash.length()&&knownHash!=job.hmi.hash;
 plan=SdPolicy::choose(firmwareMatches(job.firmware),known,observedVersion,observedSignature,job.uiVersion,job.uiSignature,hashDiff);
 plan.maintenance=job.hasMaintenance&&!maintenanceMatches();
 Serial.printf("OTA PLANO: firmware=%u IHM=%u uiAtual=%lu uiAlvo=%lu\n",plan.firmware,plan.hmi,(unsigned long)observedVersion,(unsigned long)job.uiVersion);
 if(!plan.firmware&&!plan.hmi&&!plan.maintenance){completed(true);return;}
 if(!SdExperience::same(releases[index].tag.c_str(),job.version.c_str())){showError("Versao do manifesto difere da versao escolhida.");return;}
 uint32_t missing=0;if(plan.firmware&&!verify("/drive-update/firmware.bin",job.firmware))missing+=job.firmware.size;if(plan.hmi&&!verify("/drive-update/display.tft",job.hmi))missing+=job.hmi.size;
 if(plan.maintenance&&!verify("/drive-update/maintenance.bin",job.maintenance))missing+=job.maintenance.size;
 timing=SdExperience::estimate(plan,job.firmware.size,job.hmi.size,missing,settings.getUInt("netRate",262144),job.maintenance.size);pendingManifest=body;
 summary();
}

void tap(int x,int y){
 if(working)return;
 if(screen==Summary){if(RecoveryLayout::hit(RecoveryLayout::FooterLeft,x,y)||RecoveryLayout::hit(RecoveryLayout::FooterRight,x,y)){if(RecoveryLayout::hit(RecoveryLayout::FooterLeft,x,y)){pendingManifest="";versions();}else{if(pendingManifest.isEmpty()||!phase(SdPolicy::Idle)||!storeJob(pendingManifest)||!savePlan()||!phase(5)){showError("Falha ao preparar recuperacao no SD/NVS.");return;}pendingManifest="";recover();}}}
 else if(screen==Home){if(RecoveryLayout::hit({12,174,456,42},x,y)){if(!mounted){showError("Insira um cartao FAT32 e tente novamente.");return;}if(settings.getString("ssid","").isEmpty()){showNetworks();return;}if(!connectWifi()||!fetchVersions())showError(failure);}else if(RecoveryLayout::hit({12,224,456,38},x,y))showNetworks();else if(RecoveryLayout::hit({12,270,456,38},x,y))startPanel();}
 else if(screen==Networks){if(RecoveryLayout::hit(RecoveryLayout::FooterLeft,x,y)||RecoveryLayout::hit(RecoveryLayout::FooterRight,x,y)){if(RecoveryLayout::hit(RecoveryLayout::FooterLeft,x,y))home();else if(networks<=0)showNetworks();else{listOffset=listOffset+4<networks?listOffset+4:0;networksPage();}return;}int row=RecoveryLayout::rowAt(x,y);if(row>=0&&listOffset+row<networks){chosenSsid=WiFi.SSID(listOffset+row);if(chosenSsid.isEmpty())return;input="";passwordVisible=false;keyPage=0;keyboard();}}
 else if(screen==Keyboard)keyboardTap(x,y);
 else if(screen==Versions){if(RecoveryLayout::hit(RecoveryLayout::FooterLeft,x,y)||RecoveryLayout::hit(RecoveryLayout::FooterRight,x,y)){if(RecoveryLayout::hit(RecoveryLayout::FooterLeft,x,y))home();else if(releaseCount>4){listOffset=listOffset+4<releaseCount?listOffset+4:0;versions();}else if(!connectWifi()||!fetchVersions())showError(failure);}else{int row=RecoveryLayout::rowAt(x,y);if(row>=0&&listOffset+row<releaseCount)chooseRelease(listOffset+row);}}
 else if(screen==Error&&RecoveryLayout::hit(RecoveryLayout::ErrorNetwork,x,y)&&(settings.getUChar("phase",0)==0||settings.getUChar("phase",0)==5)){showNetworks();}
 else if(screen==Error&&(RecoveryLayout::hit(RecoveryLayout::FooterLeft,x,y)||RecoveryLayout::hit(RecoveryLayout::FooterRight,x,y))){if(RecoveryLayout::hit(RecoveryLayout::FooterRight,x,y)&&SdPolicy::canExit((SdPolicy::Phase)settings.getUChar("phase",0)))startPanel();else{mounted=SD.begin(27,SPI,4000000);if(settings.getUChar("phase",0))recover();else if(settings.getString("token","").isEmpty())home();else if(settings.getString("ssid","").isEmpty())showNetworks();else if(!connectWifi()||!fetchVersions())showError(failure);}}
 else if(screen==Done&&RecoveryLayout::hit(RecoveryLayout::ChangeNetwork,x,y))startPanel();
}
void usb(){static String line;while(Serial.available()){char c=Serial.read();if(c=='\n'){line.trim();if(line=="OTA:STATUS"){Serial.printf("OTA RECOVERY token=%u phase=%u SD=%u\n",settings.getString("token","").length()?1:0,settings.getUChar("phase",0),mounted);}else if(!recoveryConsoleReady){Serial.println("OTA INICIANDO; aguarde para comandos de gravacao.");}else if(line.startsWith("OTA:TOKEN:")){String token=line.substring(10);bool valid=token.length()>=20&&token.length()<=255;for(unsigned i=0;i<token.length();++i)if(token[i]<33||token[i]>126)valid=false;if(valid&&settings.putString("token",token)==token.length())Serial.println("OTA TOKEN SALVO");else Serial.println("OTA TOKEN NAO SALVO");for(unsigned i=0;i<token.length();++i)token.setCharAt(i,0);if(settings.getUChar("phase",0))showError("Token cadastrado. Toque Tentar novamente.");else home();}else if(line=="OTA:FORMAT"){if(settings.getUChar("phase",0)!=0){Serial.println("OTA FORMAT BLOQUEADO: instalacao pendente");}else{SD.end();mounted=SD.begin(27,SPI,400000,"/sd",5,true);if(mounted){SD.mkdir("/drive-update");File test=SD.open("/drive-update/write-test.tmp",FILE_WRITE);bool good=test&&test.print("DRIVE-SD-TEST")==13;test.flush();test.close();File check=SD.open("/drive-update/write-test.tmp");good=good&&check.readString()=="DRIVE-SD-TEST";check.close();SD.remove("/drive-update/write-test.tmp");Serial.printf("OTA FORMAT SD=1 teste=%u bytes=%llu\n",good,(unsigned long long)SD.totalBytes());}else Serial.println("OTA FORMAT SD=0: cartao nao acessivel");home();}}else if(line=="OTA:STATUS")Serial.printf("OTA RECOVERY token=%u phase=%u SD=%u\n",settings.getString("token","").length()?1:0,settings.getUChar("phase",0),mounted);for(unsigned i=0;i<line.length();++i)line.setCharAt(i,0);line="";}else if(c!='\r'){if(line.length()<280)line+=c;else{line="";Serial.println("OTA COMANDO LONGO RECUSADO");}}}}
void setup(){
 Serial.begin(115200);settings.begin("drive-ota",false);display.begin(115200,SERIAL_8N1,16,17);for(unsigned i=0;i<24;i++){usb();delay(50);}cmd("bkcmd=0");cmd("sleep=0");cmd("tm0.en=0");cmd("tsw 255,0");cmd("sendxy=1");
 uint32_t observedUi=0,observedSig=0;nativeUi=displayValue("ui",observedUi)&&displayValue("uisig",observedSig)&&((observedUi==3000&&observedSig==142362082)||(observedUi==3001&&observedSig==142362083)||(observedUi==3002&&observedSig==142362084)||(observedUi==3003&&observedSig==142362085));
 uint32_t theme=0;if(displayValue("theme",theme)&&theme<5){uiTheme=theme;const uint16_t accents[]={64448,14047,2016,65535,42325};ORANGE=accents[theme];}
 SPI.begin(18,19,23,27);mounted=SD.begin(27,SPI,4000000);if(mounted)SD.mkdir("/drive-update");WiFi.mode(WIFI_STA);
 recoveryConsoleReady=true;usb();if(settings.getUChar("phase",0))recover();else home();
}
void loop(){
 if(screen==Keyboard&&pressedKey>=0&&(int32_t)(millis()-keyHighlightUntil)>=0){paintKey(pressedKey);pressedKey=-1;}
 usb();static uint8_t packet[9];static unsigned used=0;
 while(display.available()){uint8_t b=display.read();if(!used){if(b!=0x67)continue;packet[used++]=b;continue;}packet[used++]=b;if(used==9){if(packet[6]==255&&packet[7]==255&&packet[8]==255&&packet[5]==0)tap((packet[1]<<8)|packet[2],(packet[3]<<8)|packet[4]);used=0;}}
 delay(2);
}
