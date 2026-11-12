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

// Recovery is a separate application: never link this sketch into the panel.
// No eFuse writes, no partition-table writes and no TLS verification bypass.
HardwareSerial display(2);
Preferences settings;
const char *REPO="ElidioPeirao/eprojects-drive";
constexpr uint16_t BG=0, FG=65535, ORANGE=64512;
String failure, input, chosenSsid;
enum Screen {Home,Networks,Keyboard,Versions,Summary,Progress,Error,Done};
Screen screen=Home;
int listOffset=0, networks=0, releaseCount=0, keyPage=0;
struct Release {String tag, manifest, firmware, hmi;};
Release releases[10];
struct Payload {String url,hash;uint32_t size=0;};
struct Job {String version;uint32_t uiVersion=0,uiSignature=0;Payload firmware,hmi;};
Job job;
SdPolicy::Plan plan={true,true};
bool mounted=false, working=false;
uint32_t lastProgress=0;
String pendingManifest,progressMessage;
SdExperience::Estimate timing={};

void cmd(const String&s){display.print(s);display.write(255);display.write(255);display.write(255);}
String clean(String s){String out;for(unsigned i=0;i<s.length()&&out.length()<70;++i){char c=s[i];if(c>=32&&c<127&&c!='"'&&c!='\\')out+=c;}return out;}
void label(int x,int y,int w,int h,String text,uint16_t color=FG){cmd("xstr "+String(x)+","+String(y)+","+String(w)+","+String(h)+",0,"+String(color)+","+String(BG)+",0,1,1,\""+clean(text)+"\"");}
void button(int x,int y,int w,int h,String text){cmd("fill "+String(x)+","+String(y)+","+String(w)+","+String(h)+",6371");label(x+4,y,w-8,h,text,ORANGE);}
void header(String title){cmd("cls "+String(BG));label(12,5,460,28,"DRIVE | "+title,ORANGE);}
String userMessage(const String&message){
 if(message.indexOf("Wi-Fi")>=0||message.indexOf("WiFi")>=0||message.indexOf("horario")>=0)return "Confira a conexao Wi-Fi e tente novamente.";
 if(message.indexOf("Token")>=0||message.indexOf("token")>=0||message.indexOf("permissao")>=0)return "Servico de atualizacoes indisponivel. Contate o suporte.";
 if(message.indexOf("compativel")>=0)return "Esta versao nao e compativel com o aparelho.";
 return "Nao foi possivel concluir. Tente novamente ou contate o suporte.";
}
String durationText(uint32_t seconds){uint32_t minutes=(seconds+59)/60;if(!minutes)return "Sem atualizacao necessaria";if(minutes<60)return String(minutes)+" min";return String(minutes/60)+" h "+String(minutes%60)+" min";}
void showError(String message){failure=message;Serial.println("OTA ERRO: "+message);screen=Error;header("Atualizacao interrompida");label(16,55,448,96,userMessage(message));label(16,160,448,46,"O sistema de recuperacao permanece disponivel.");button(12,268,220,42,"Tentar novamente");if(SdPolicy::canExit((SdPolicy::Phase)settings.getUChar("phase",0)))button(244,268,224,42,"Voltar ao painel");if(settings.getUChar("phase",0)==5)button(12,220,456,36,"Alterar Wi-Fi");}
void progress(String message,uint32_t got=0,uint32_t total=0){
 uint32_t now=millis();if(got&&now-lastProgress<350&&got<total)return;lastProgress=now;
 bool redraw=screen!=Progress||progressMessage!=message;screen=Progress;
 if(redraw){progressMessage=message;header("Atualizando");label(16,50,448,66,message);label(16,235,448,45,"Mantenha o aparelho ligado.");if(timing.total)label(16,280,448,28,"Estimativa total: "+durationText(timing.total));}
 if(total){unsigned pct=min(100U,(unsigned)((uint64_t)got*100/total));label(16,125,448,40,String(pct)+"%",ORANGE);cmd("fill 16,183,448,12,6371");if(pct)cmd("fill 16,183,"+String(448*pct/100)+",12,"+String(ORANGE));}
}
const char*str(cJSON*j,const char*k){auto*v=cJSON_GetObjectItemCaseSensitive(j,k);return cJSON_IsString(v)?v->valuestring:"";}
uint32_t number(cJSON*j,const char*k){auto*v=cJSON_GetObjectItemCaseSensitive(j,k);return cJSON_IsNumber(v)&&v->valuedouble>=0&&v->valuedouble<=UINT32_MAX?(uint32_t)v->valuedouble:0;}
bool phase(uint8_t p){return settings.putUChar("phase",p)==1;}
bool githubUrl(const String&url){String prefix="https://api.github.com/repos/"+String(REPO)+"/releases/assets/";if(!url.startsWith(prefix)||url.length()==prefix.length())return false;for(unsigned i=prefix.length();i<url.length();++i)if(url[i]<'0'||url[i]>'9')return false;return true;}
bool signedUrl(const String&url){return url.startsWith("https://release-assets.githubusercontent.com/")||url.startsWith("https://objects.githubusercontent.com/");}
struct Http {
 esp_http_client_handle_t handle=nullptr;
 String location;
 static esp_err_t event(esp_http_client_event_t*e){if(e->event_id==HTTP_EVENT_ON_HEADER&&e->header_key&&e->header_value&&!strcasecmp(e->header_key,"Location"))static_cast<Http*>(e->user_data)->location=e->header_value;return ESP_OK;}
 ~Http(){if(handle){esp_http_client_close(handle);esp_http_client_cleanup(handle);}}
 bool open(String url){
  String token=settings.getString("token","");
  for(unsigned redirects=0;redirects<4;++redirects){
   bool api=url.startsWith("https://api.github.com/");
   if(!api&&!signedUrl(url)){failure="Endereco de download nao permitido.";return false;}
   location="";esp_http_client_config_t config={};config.url=url.c_str();config.timeout_ms=20000;config.crt_bundle_attach=esp_crt_bundle_attach;config.disable_auto_redirect=true;config.buffer_size=2048;config.event_handler=event;config.user_data=this;
   handle=esp_http_client_init(&config);if(!handle){failure="Sem memoria para HTTPS.";return false;}
   esp_http_client_set_header(handle,"User-Agent","DRIVE-Recovery/3.0.0");
   if(api){if(token.isEmpty()){failure="Cadastre o token pelo USB.";return false;}String auth="Bearer "+token;esp_http_client_set_header(handle,"Authorization",auth.c_str());esp_http_client_set_header(handle,"Accept",githubUrl(url)?"application/octet-stream":"application/vnd.github+json");esp_http_client_set_header(handle,"X-GitHub-Api-Version","2022-11-28");}
   if(esp_http_client_open(handle,0)!=ESP_OK){failure="Falha HTTPS. Confira Wi-Fi e horario.";return false;}
   esp_http_client_fetch_headers(handle);int status=esp_http_client_get_status_code(handle);
   if(status==200)return true;
   if(status==301||status==302||status==303||status==307||status==308){String next=location;esp_http_client_close(handle);esp_http_client_cleanup(handle);handle=nullptr;if(!signedUrl(next)){failure="Redirecionamento GitHub nao permitido.";return false;}url=next;continue;}
   failure=status==401||status==403?"Token expirado, sem permissao ou limite GitHub.":status==404?"Repositorio/arquivo privado indisponivel.":"GitHub HTTP "+String(status);return false;
  }failure="Excesso de redirecionamentos.";return false;
 }
};
bool getJson(const String&url,String&body,size_t limit){Http h;if(!h.open(url))return false;char chunk[1024];body="";while(true){int n=esp_http_client_read(h.handle,chunk,sizeof(chunk));if(n<0){failure="Download interrompido.";return false;}if(!n)break;if(body.length()+n>limit){failure="Resposta maior que o limite.";return false;}body.concat(chunk,n);delay(1);}return esp_http_client_is_complete_data_received(h.handle);}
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
 while(millis()-start<900){while(display.available()){uint8_t b=display.read();if(!used){if(b!=0x71)continue;packet[used++]=b;continue;}packet[used++]=b;if(used==8){if(packet[5]==255&&packet[6]==255&&packet[7]==255){value=(uint32_t)packet[1]|((uint32_t)packet[2]<<8)|((uint32_t)packet[3]<<16)|((uint32_t)packet[4]<<24);return true;}used=0;}}delay(1);}return false;
}
bool readPlan(){if(!settings.getBool("planOk",false))return false;plan={settings.getBool("needFw",true),settings.getBool("needHmi",true)};return true;}
bool savePlan(){return settings.putBool("planOk",false)==1&&settings.putBool("needFw",plan.firmware)==1&&settings.putBool("needHmi",plan.hmi)==1&&settings.putBool("planOk",true)==1;}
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
bool decodeJob(String json){cJSON*r=cJSON_Parse(json.c_str());if(!r){failure="Manifesto invalido.";return false;}job.uiVersion=number(r,"uiVersion");job.uiSignature=number(r,"uiSignature");bool ok=String(str(r,"format"))=="drive-sd-update-v1"&&String(str(r,"target"))=="esp32-classic-recovery-v1"&&String(str(r,"nextion"))=="NX4832T035_011"&&job.uiVersion>=2100&&job.uiSignature>0&&parsePayload(r,"firmware",job.firmware)&&parsePayload(r,"ihm",job.hmi)&&SdPolicy::sizeAllowed(job.firmware.size,job.hmi.size);job.version=str(r,"version");ok=ok&&SdExperience::supported(job.version.c_str());cJSON_Delete(r);if(!ok)failure="Pacote incompativel com este aparelho.";return ok;}
bool loadJob(){File f=SD.open("/drive-update/job.json");if(!f||f.size()>8192){failure="Manifesto de recuperacao ausente/invalido.";return false;}String s=f.readString();return decodeJob(s);}
bool storeJob(String json){File f=SD.open("/drive-update/job.tmp",FILE_WRITE);if(!f)return false;bool ok=f.print(json)==json.length();f.flush();f.close();if(!ok)return false;SD.remove("/drive-update/job.json");return SD.rename("/drive-update/job.tmp","/drive-update/job.json");}
bool connectWifi(){
 String ssid=settings.getString("ssid",""),password=settings.getString("wifi","");if(ssid.isEmpty()){failure="Selecione uma rede Wi-Fi.";return false;}
 progress("Conectando ao Wi-Fi...");WiFi.mode(WIFI_STA);WiFi.begin(ssid.c_str(),password.c_str());uint32_t start=millis();while(WiFi.status()!=WL_CONNECTED&&millis()-start<20000){delay(100);}password="";if(WiFi.status()!=WL_CONNECTED){failure="Wi-Fi nao conectou. Confira a senha.";return false;}
 progress("Preparando conexao...");configTime(0,0,"pool.ntp.org","time.google.com");start=millis();while(time(nullptr)<1735689600&&millis()-start<20000)delay(100);if(time(nullptr)<1735689600){failure="Nao foi possivel sincronizar o horario.";return false;}return true;
}
void home(){screen=Home;header("Atualizacoes");label(16,55,448,42,"Mantenha seu DRIVE atualizado.");label(16,108,448,50,settings.getString("token","").length()?"Escolha uma versao e confirme para instalar.":"Servico indisponivel. Contate o suporte.");button(12,174,456,42,"Buscar atualizacoes");button(12,224,456,38,"Alterar Wi-Fi");button(12,270,456,38,"Voltar ao painel");}
void showNetworks(){progress("Procurando redes Wi-Fi...");networks=WiFi.scanNetworks();listOffset=0;screen=Networks;header("Escolha a rede | 2.4 GHz");for(int i=0;i<5&&i<networks;++i)button(12,42+i*42,456,38,WiFi.SSID(i));button(12,268,220,42,"Voltar");button(244,268,224,42,"Mais redes");}
const char*keys[]={"1234567890qwertyuiopasdfghjklzxcvbnm","1234567890QWERTYUIOPASDFGHJKLZXCVBNM","!@#$%^&*()-_=+[]{};:',.<>/?\\|`~\""};
void keyboard(){screen=Keyboard;header("Senha Wi-Fi");label(12,34,456,32,String(input.length())+" caracteres | "+chosenSsid);const char*k=keys[keyPage];for(unsigned i=0;i<strlen(k);++i)button(4+(i%10)*47,76+(i/10)*37,43,33,String(k[i]));button(4,228,112,34,"ABC/123");button(122,228,112,34,"Espaco");button(240,228,112,34,"Apagar");button(358,228,118,34,"Limpar");button(4,274,230,38,"Cancelar");button(240,274,236,38,"Conectar");}
void versions(){screen=Versions;header("Escolha a versao");for(int i=0;i<5&&listOffset+i<releaseCount;++i)button(12,42+i*42,456,38,releases[listOffset+i].tag);if(!releaseCount)label(12,60,456,120,"Nenhuma versao compativel publicada.");button(12,268,220,42,"Voltar");button(244,268,224,42,"Mais versoes");}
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
void startPanel(){if(!SdPolicy::canExit((SdPolicy::Phase)settings.getUChar("phase",0))){showError("Instalacao pendente. Recupere antes de abrir o painel.");return;}auto*p=esp_partition_find_first(ESP_PARTITION_TYPE_APP,ESP_PARTITION_SUBTYPE_APP_OTA_0,"drive");esp_app_desc_t desc;if(!p||esp_ota_get_partition_description(p,&desc)!=ESP_OK||esp_ota_set_boot_partition(p)!=ESP_OK){showError("Painel ausente. Conclua a instalacao.");return;}Preferences panel;panel.begin("ep-bt",false);bool saved=panel.putBool("nxpermit",false)==1; saved=(panel.putBool("nxbridge",false)==1)&&saved;saved=(panel.putBool("nxconfirm",false)==1)&&saved;saved=(panel.putBool("resume_bt",true)==1)&&saved;panel.end();if(!saved||!phase(SdPolicy::Idle)){showError("Falha finalizando registro da atualizacao.");return;}cmd("sendxy=0");ESP.restart();}
void recover(){
 working=true;uint8_t stage=settings.getUChar("phase",0);
 if(!SdPolicy::knownPhase(stage)){working=false;showError("Registro de atualizacao invalido. Recuperacao por USB necessaria.");return;}
 if(!mounted||!loadJob()){working=false;showError(mounted?failure:"Insira o cartao da atualizacao e tente novamente.");return;}
 if(!readPlan()){working=false;showError("Plano de instalacao ausente. Recupere pelo USB.");return;}
 if(stage==5){if(!connectWifi()||(plan.firmware&&!download("/drive-update/firmware.bin",job.firmware,"Baixando atualizacao do sistema"))||(plan.hmi&&!download("/drive-update/display.tft",job.hmi,"Baixando atualizacao da tela"))||!phase(SdPolicy::Downloaded)){working=false;showError(failure);return;}}
 // All payloads must be intact before either device is changed, including retries.
 progress("Verificando a atualizacao...");
 if((plan.firmware&&!verify("/drive-update/firmware.bin",job.firmware))||(plan.hmi&&!verify("/drive-update/display.tft",job.hmi))){working=false;showError("Arquivo ausente ou corrompido. Preserve o cartao e recupere os arquivos.");return;}
 stage=settings.getUChar("phase",0);
 if(stage==SdPolicy::Downloaded||stage==SdPolicy::InstallingHmi){
  if(plan.hmi){if(!phase(SdPolicy::InstallingHmi)||!installHmi()){working=false;showError(failure);return;}uint32_t version=0,signature=0;if(!displayValue("ui",version)||!displayValue("uisig",signature)||version!=job.uiVersion||signature!=job.uiSignature){working=false;showError("A IHM instalada nao confirmou sua identidade.");return;}if(settings.putString("hmiSha",job.hmi.hash)!=job.hmi.hash.length()||settings.putUInt("hmiSig",signature)!=4){working=false;showError("Falha registrando identidade da IHM.");return;}}
  if(!phase(SdPolicy::InstallingEsp)){working=false;showError("Falha salvando etapa de instalacao.");return;}
 }
 if(settings.getUChar("phase",0)==SdPolicy::InstallingEsp){if((plan.firmware&&!installEsp())||!phase(SdPolicy::Complete)){working=false;showError(failure);return;}}
 working=false;screen=Done;header("Atualizacao concluida");label(12,55,456,100,job.version+" instalada. Confirme para iniciar.");button(12,260,456,45,"Confirmar e reiniciar");
}
void chooseRelease(unsigned index){
 if(index>=(unsigned)releaseCount)return;String body;progress("Comparando firmware e interface...");if(!getJson(releases[index].manifest,body,8192)||!decodeJob(body)){showError(failure);return;}
 uint32_t observedVersion=0,observedSignature=0;bool known=displayValue("ui",observedVersion)&&displayValue("uisig",observedSignature);
 String knownHash=settings.getString("hmiSha","");bool hashDiff=known&&settings.getUInt("hmiSig",0)==observedSignature&&knownHash.length()&&knownHash!=job.hmi.hash;
 plan=SdPolicy::choose(firmwareMatches(job.firmware),known,observedVersion,observedSignature,job.uiVersion,job.uiSignature,hashDiff);
 Serial.printf("OTA PLANO: firmware=%u IHM=%u uiAtual=%lu uiAlvo=%lu\n",plan.firmware,plan.hmi,(unsigned long)observedVersion,(unsigned long)job.uiVersion);
 if(!plan.firmware&&!plan.hmi){screen=Done;header("Sistema atualizado");label(12,60,456,90,"Sistema e tela ja estao atualizados.");button(12,260,456,45,"Voltar ao painel");return;}
 if(!SdExperience::same(releases[index].tag.c_str(),job.version.c_str())){showError("Versao do manifesto difere da versao escolhida.");return;}
 uint32_t missing=0;if(plan.firmware&&!verify("/drive-update/firmware.bin",job.firmware))missing+=job.firmware.size;if(plan.hmi&&!verify("/drive-update/display.tft",job.hmi))missing+=job.hmi.size;
 timing=SdExperience::estimate(plan,job.firmware.size,job.hmi.size,missing,settings.getUInt("netRate",262144));pendingManifest=body;
 screen=Summary;header("Atualizar para "+job.version);label(16,48,448,32,"Sera atualizado automaticamente:");
 label(16,88,448,42,plan.firmware&&plan.hmi?"Sistema + Tela":plan.firmware?"Somente o sistema":"Somente a tela",ORANGE);
 label(16,145,448,36,"Tempo estimado total: "+durationText(timing.total));
 label(16,193,448,52,"A duracao pode variar com a conexao.");button(12,268,220,42,"Voltar");button(244,268,224,42,"Atualizar agora");
}

void tap(int x,int y){
 if(working)return;
 if(screen==Summary){if(y>=268){if(x<240){pendingManifest="";versions();}else{if(pendingManifest.isEmpty()||!phase(SdPolicy::Idle)||!storeJob(pendingManifest)||!savePlan()||!phase(5)){showError("Falha ao preparar recuperacao no SD/NVS.");return;}pendingManifest="";recover();}}}
 else if(screen==Home){if(y>=174&&y<216){if(!mounted){showError("Insira um cartao FAT32 e tente novamente.");return;}if(settings.getString("ssid","").isEmpty()){showNetworks();return;}if(!connectWifi()||!fetchVersions())showError(failure);}else if(y>=224&&y<262)showNetworks();else if(y>=270)startPanel();}
 else if(screen==Networks){if(y>=268){if(x<240)home();else{listOffset=(listOffset+5<networks)?listOffset+5:0;header("Escolha a rede | 2.4 GHz");for(int i=0;i<5&&listOffset+i<networks;++i)button(12,42+i*42,456,38,WiFi.SSID(listOffset+i));button(12,268,220,42,"Voltar");button(244,268,224,42,"Mais redes");}return;}int row=(y-42)/42;if(y>=42&&row>=0&&row<5&&listOffset+row<networks){chosenSsid=WiFi.SSID(listOffset+row);input="";keyPage=0;keyboard();}}
 else if(screen==Keyboard){if(y>=274){if(x<240){input="";home();return;}if(settings.putString("ssid",chosenSsid)!=chosenSsid.length()||settings.putString("wifi",input)!=input.length()){showError("Falha salvando rede.");return;}input="";if(settings.getUChar("phase",0)==5){recover();return;}if(!connectWifi()||!fetchVersions())showError(failure);return;}if(y>=228){if(x<120)keyPage=(keyPage+1)%3;else if(x<238){if(input.length()<63)input+=' ';}else if(x<356){if(input.length())input.remove(input.length()-1);}else input="";keyboard();return;}if(y>=76&&y<224){unsigned k=((y-76)/37)*10+(x-4)/47;if(x>=4&&k<strlen(keys[keyPage])&&input.length()<63)input+=keys[keyPage][k];keyboard();}}
 else if(screen==Versions){if(y>=268){if(x<240)home();else{listOffset=listOffset+5<releaseCount?listOffset+5:0;versions();}}else if(y>=42&&y<252)chooseRelease(listOffset+(y-42)/42);}
 else if(screen==Error&&y>=220&&y<256&&settings.getUChar("phase",0)==5){showNetworks();}
 else if(screen==Error&&y>=268){if(x>=240&&SdPolicy::canExit((SdPolicy::Phase)settings.getUChar("phase",0)))startPanel();else{mounted=SD.begin(27,SPI,4000000);if(settings.getUChar("phase",0))recover();else if(settings.getString("token","").isEmpty())home();else if(settings.getString("ssid","").isEmpty())showNetworks();else if(!connectWifi()||!fetchVersions())showError(failure);}}
 else if(screen==Done&&y>=260)startPanel();
}
void usb(){static String line;while(Serial.available()){char c=Serial.read();if(c=='\n'){line.trim();if(line.startsWith("OTA:TOKEN:")){String token=line.substring(10);bool valid=token.length()>=20&&token.length()<=255;for(unsigned i=0;i<token.length();++i)if(token[i]<33||token[i]>126)valid=false;if(valid&&settings.putString("token",token)==token.length())Serial.println("OTA TOKEN SALVO");else Serial.println("OTA TOKEN NAO SALVO");for(unsigned i=0;i<token.length();++i)token.setCharAt(i,0);if(settings.getUChar("phase",0))showError("Token cadastrado. Toque Tentar novamente.");else home();}else if(line=="OTA:FORMAT"){if(settings.getUChar("phase",0)!=0){Serial.println("OTA FORMAT BLOQUEADO: instalacao pendente");}else{SD.end();mounted=SD.begin(27,SPI,400000,"/sd",5,true);if(mounted){SD.mkdir("/drive-update");File test=SD.open("/drive-update/write-test.tmp",FILE_WRITE);bool good=test&&test.print("DRIVE-SD-TEST")==13;test.flush();test.close();File check=SD.open("/drive-update/write-test.tmp");good=good&&check.readString()=="DRIVE-SD-TEST";check.close();SD.remove("/drive-update/write-test.tmp");Serial.printf("OTA FORMAT SD=1 teste=%u bytes=%llu\n",good,(unsigned long long)SD.totalBytes());}else Serial.println("OTA FORMAT SD=0: cartao nao acessivel");home();}}else if(line=="OTA:STATUS")Serial.printf("OTA RECOVERY token=%u phase=%u SD=%u\n",settings.getString("token","").length()?1:0,settings.getUChar("phase",0),mounted);for(unsigned i=0;i<line.length();++i)line.setCharAt(i,0);line="";}else if(c!='\r'){if(line.length()<280)line+=c;else{line="";Serial.println("OTA COMANDO LONGO RECUSADO");}}}}
void setup(){
 Serial.begin(115200);settings.begin("drive-ota",false);display.begin(115200,SERIAL_8N1,16,17);delay(1200);cmd("bkcmd=0");cmd("sleep=0");cmd("tm0.en=0");cmd("tsw 255,0");cmd("sendxy=1");
 SPI.begin(18,19,23,27);mounted=SD.begin(27,SPI,4000000);if(mounted)SD.mkdir("/drive-update");WiFi.mode(WIFI_STA);
 if(settings.getUChar("phase",0))recover();else if(settings.getString("token","").isEmpty())home();else if(settings.getString("ssid","").isEmpty())showNetworks();else if(!connectWifi()||!fetchVersions())showError(failure);
}
void loop(){
 usb();static uint8_t packet[9];static unsigned used=0;
 while(display.available()){uint8_t b=display.read();if(!used){if(b!=0x67)continue;packet[used++]=b;continue;}packet[used++]=b;if(used==9){if(packet[6]==255&&packet[7]==255&&packet[8]==255&&packet[5]==0)tap((packet[1]<<8)|packet[2],(packet[3]<<8)|packet[4]);used=0;}}
 delay(2);
}
