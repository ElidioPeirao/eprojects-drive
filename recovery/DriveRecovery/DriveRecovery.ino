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
#include "LatestPolicy.h"
#include "RecoveryBuild.h"
#include "SdClockPolicy.h"
#include "RecoveryLayout.h"
#include "MaintenancePolicy.h"
#include "BuildClock.h"
#include "ClockPolicy.h"
#include "HttpBufferPolicy.h"
#include "NetworkJobs.h"
#include "NetworkGate.h"
#include "NativeState.h"
#include "DisplayTiming.h"
#include <sys/time.h>
#include <new>

// Recovery is a separate application: never link this sketch into the panel.
// No eFuse writes, no partition-table writes and no TLS verification bypass.
HardwareSerial display(2);DisplayTiming::Trace displayTrace;bool decorativeDrawing=false;int progressBackShown=-1;
Preferences settings;
const char *REPO="ElidioPeirao/eprojects-drive";
constexpr uint16_t BG=2146, FG=65535, CARD=4291, BORDER=12777, MUTED=35986;
uint16_t ORANGE=64448;unsigned uiTheme=0;
String failure, input, chosenSsid;
enum Screen {Home,Networks,Keyboard,Versions,Summary,Progress,Error,Done};
Screen screen=Home;
int listOffset=0, networks=0, releaseCount=0, keyPage=0;
struct Release {String tag,manifest,firmware,hmi,manifestHash;uint32_t manifestSize=0;};
Release releases[10];
using Payload=NetworkJobs::Payload;
struct Job {String version;uint32_t uiVersion=0,uiSignature=0;Payload firmware,hmi,maintenance,library;bool hasMaintenance=false,hasLibrary=false,libraryCompatible=false;};
Job job;
SdPolicy::Plan plan={true,true};
bool mounted=false, working=false,recoveryConsoleReady=false,libraryOnly=false,libraryUpdating=false;
void usb();
uint32_t lastProgress=0;
String pendingManifest,progressMessage,homeStatus;
SdExperience::Estimate timing={};
bool passwordVisible=false,networkSelectionRequested=false;
int pressedKey=-1;uint32_t keyHighlightUntil=0;
void showNetworks();void keyboardInput();void keyboardKeys();
NetworkGate networkGate;NetworkJobs::Request*networkRequest=nullptr;unsigned networkOutstanding=0;
NetworkJobs::WifiItem cachedWifi[32];
uint32_t observedUiVersion=0,observedUiSignature=0;bool observedUiKnown=false,payloadsChecked=false;
uint32_t networkUiAt=0;unsigned networkUiStep=0;bool scanRequested=false;
void beginLibrarySync();void libraryConnect();void libraryDownload();void finishWithLibrary();bool publishLibrary();String libraryPath();
void home();void noUpdates();void versions();void networksPage();void recover();void chooseRelease(unsigned index);
void progressBack();void cancelToHome();void busyFeedback(uint32_t now);void cancelNetwork();bool submitNetwork(NetworkJobs::Request*request);void networkTick();void beginBrowse(bool resume=false);void beginReleasePage(unsigned page);void beginDownload(unsigned next=0);void beginFileVerification();


extern bool nativeUi;
void nVisible(const char*,bool);
void nText(const char*,String);
void cmd(const String&s){if(s!="sendme"&&!decorativeDrawing)displayTrace.command(millis());display.print(s);display.write(255);display.write(255);display.write(255);}
String clean(String s){String out;unsigned count=0;for(unsigned i=0;i<s.length()&&count<70;++i){char c=s[i];if(c>=32&&c<127){if(c=='"'||c=='\\')out+='\\';out+=c;++count;}}return out;}
void roundBox(int x,int y,int w,int h,uint16_t color,int radius=6){if(w<=0||h<=0)return;int r=min(radius,min(w,h)/2);cmd("fill "+String(x+r)+","+String(y)+","+String(w-2*r)+","+String(h)+","+String(color));cmd("fill "+String(x)+","+String(y+r)+","+String(w)+","+String(h-2*r)+","+String(color));for(int cx:{x+r,x+w-r-1})for(int cy:{y+r,y+h-r-1})cmd("cirs "+String(cx)+","+String(cy)+","+String(r)+","+String(color));}
void boxText(int x,int y,int w,int h,String text,uint16_t color,uint16_t background,unsigned font=0,unsigned align=0){cmd("xstr "+String(x)+","+String(y)+","+String(w)+","+String(h)+","+String(font)+","+String(color)+","+String(background)+","+String(align)+",1,1,\""+clean(text)+"\"");}
void label(int x,int y,int w,int h,String text,uint16_t color=FG){boxText(x,y,w,h,text,color,BG);}
void button(int x,int y,int w,int h,String text){if(nativeUi&&screen==Progress&&text=="Trocar rede"){nText("tEta","");nVisible("pChange",true);return;}bool primary=text=="Conectar"||text=="Atualizar agora"||text=="Buscar atualizacoes"||text=="Confirmar e reiniciar";uint16_t bg=primary?ORANGE:CARD;roundBox(x,y,w,h,bg);boxText(x+6,y,w-12,h,text,primary?BG:FG,bg,0,1);}
void header(String title){progressBackShown=-1;pressedKey=-1;keyHighlightUntil=0;cmd("cls "+String(BG));cmd("pic 12,8,"+String(976+uiTheme));boxText(46,5,408,32,title,FG,BG,1);cmd("line 12,43,467,43,"+String(BORDER));}
void wifiIcon(int x,int y,int bars){for(int b=0;b<4;b++){int h=5+b*4;cmd("fill "+String(x+b*6)+","+String(y+17-h)+",4,"+String(h)+","+String(b<bars?ORANGE:BORDER));}}
void drawListRow(unsigned row,String title,String hint,bool radio=false,int bars=0,bool locked=false){auto r=RecoveryLayout::row(row);roundBox(r.x,r.y,r.w,r.h,CARD);if(radio)wifiIcon(24,r.y+9,bars);else boxText(24,r.y+1,24,34,"v",ORANGE,CARD,0,1);if(title.length()>34)title=title.substring(0,31)+"...";boxText(58,r.y+1,306,34,title,FG,CARD);if(hint.length())boxText(361,r.y+1,73,34,hint,MUTED,CARD,0,1);if(locked){cmd("cir 443,"+String(r.y+14)+",3,"+String(MUTED));cmd("draw 438,"+String(r.y+15)+",448,"+String(r.y+23)+","+String(MUTED));}else boxText(439,r.y+1,20,34,">",MUTED,CARD,0,1);}
String userMessage(const String&message){
 if(message.indexOf("Biblioteca pendente")>=0)return "Sistema pronto. Biblioteca pendente; tente novamente.";
 if(message.indexOf("horario")>=0)return "Wi-Fi conectado. Nao foi possivel preparar o relogio seguro.";
 if(message.indexOf("cartao")>=0||message.indexOf("SD")>=0)return "Nao foi possivel salvar a atualizacao. Tente novamente.";
 if(message.indexOf("HTTPS")>=0)return "Wi-Fi conectado. Falha no acesso seguro ao servidor.";
 if(message.indexOf("Wi-Fi")>=0||message.indexOf("WiFi")>=0)return "Nao conectou a rede. Confira a senha ou troque de rede.";
 if(message.indexOf("Token")>=0||message.indexOf("token")>=0||message.indexOf("permissao")>=0)return "Servico de atualizacoes indisponivel. Contate o suporte.";
 if(message.indexOf("compativel")>=0)return "Esta versao nao e compativel com o aparelho.";
 return "Nao foi possivel concluir. Tente novamente ou contate o suporte.";
}
String durationText(uint32_t seconds){uint32_t minutes=(seconds+59)/60;if(!minutes)return "Sem atualizacao necessaria";if(minutes<60)return String(minutes)+" min";return String(minutes/60)+" h "+String(minutes%60)+" min";}
void progressBack(){bool allowed=SdPolicy::canExit((SdPolicy::Phase)settings.getUChar("phase",0));if(progressBackShown==(allowed?1:0))return;progressBackShown=allowed?1:0;auto b=RecoveryLayout::ProgressBack;boxText(b.x,b.y,b.w,b.h,allowed?"< Voltar":"",ORANGE,BG,0,0);}
#include "NativeUi.h"

void showError(String message){if(networkSelectionRequested){networkSelectionRequested=false;showNetworks();return;}failure=message;Serial.println("OTA ERRO: "+message);if(nativeUi){nError(message);return;}screen=Error;header("Atualizacao interrompida");label(16,55,448,96,userMessage(message));label(16,160,448,46,"O sistema de recuperacao permanece disponivel.");button(12,270,220,40,"Tentar novamente");if(SdPolicy::canExit((SdPolicy::Phase)settings.getUChar("phase",0)))button(244,270,224,40,"Voltar ao painel");if(settings.getUChar("phase",0)==0||settings.getUChar("phase",0)==5||(libraryUpdating&&settings.getUChar("phase",0)==4))button(12,220,456,36,"Trocar rede");}
void progress(String message,uint32_t got=0,uint32_t total=0){
 if(nativeUi){nProgress(message,got,total);return;}
 uint32_t now=millis();if(got&&now-lastProgress<350&&got<total)return;lastProgress=now;bool redraw=screen!=Progress||progressMessage!=message;screen=Progress;
 if(redraw){progressMessage=message;header("Atualizando o DRIVE");roundBox(12,66,456,146,CARD);boxText(28,80,284,64,message,FG,CARD);label(16,227,448,28,"Mantenha o aparelho ligado.",MUTED);if(timing.total){roundBox(12,266,456,42,CARD);boxText(22,270,436,34,"Tempo estimado: "+durationText(timing.total),MUTED,CARD,0,1);}}
 progressBack();if(total){unsigned pct=min(100U,(unsigned)((uint64_t)got*100/total));boxText(318,82,136,70,String(pct)+"%",ORANGE,CARD,2,1);roundBox(28,176,424,9,BORDER,4);if(pct)roundBox(28,176,424*pct/100,9,ORANGE,4);}
}
void summary(){if(nativeUi){nSummary();return;}screen=Summary;header("Confirmar atualizacao");label(16,52,448,22,"Versao "+job.version,MUTED);roundBox(12,84,456,60,CARD);boxText(26,91,428,42,libraryOnly?"Biblioteca de diagnostico":(plan.firmware||plan.maintenance)&&plan.hmi?"Sistema + Tela":(plan.firmware||plan.maintenance)?"Somente o sistema":"Somente a tela",FG,CARD,1,1);roundBox(12,155,456,74,CARD);boxText(26,159,428,24,"TEMPO ESTIMADO TOTAL",MUTED,CARD,0,1);boxText(26,185,428,34,durationText(timing.total),ORANGE,CARD,1,1);label(16,235,448,24,"A duracao pode variar com a conexao.",MUTED);button(12,270,220,40,"Voltar");button(244,270,224,40,"Atualizar agora");}
void completed(bool already=false){if(nativeUi){nDone(already);return;}screen=Done;header(already?"Tudo atualizado":"Atualizacao concluida");roundBox(12,74,456,146,CARD);boxText(28,88,424,42,already?"Seu DRIVE esta atualizado":"Pronto para continuar",ORANGE,CARD,1,1);boxText(28,143,424,52,already?"Sistema e tela ja estao na versao escolhida.":"A atualizacao foi concluida. Confirme para reiniciar.",FG,CARD,0,1);button(12,270,456,40,already?"Voltar ao painel":"Confirmar e reiniciar");}
const char*str(cJSON*j,const char*k){auto*v=cJSON_GetObjectItemCaseSensitive(j,k);return cJSON_IsString(v)?v->valuestring:"";}
uint32_t number(cJSON*j,const char*k){auto*v=cJSON_GetObjectItemCaseSensitive(j,k);return cJSON_IsNumber(v)&&v->valuedouble>=0&&v->valuedouble<=UINT32_MAX?(uint32_t)v->valuedouble:0;}
bool phase(uint8_t p){return settings.putUChar("phase",p)==1;}
bool githubUrl(const String&url){String prefix="https://api.github.com/repos/"+String(REPO)+"/releases/assets/";if(!url.startsWith(prefix)||url.length()==prefix.length())return false;for(unsigned i=prefix.length();i<url.length();++i)if(url[i]<'0'||url[i]>'9')return false;return true;}
bool signedUrl(const String&url){return url.startsWith("https://release-assets.githubusercontent.com/")||url.startsWith("https://objects.githubusercontent.com/");}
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
bool parsePayload(cJSON*root,const char*key,Payload&out){auto*v=cJSON_GetObjectItemCaseSensitive(root,key);out.url=str(v,"url");out.hash=str(v,"sha256");out.size=number(v,"size");return githubUrl(out.url)&&SdPolicy::hashText(out.hash.c_str());}
bool decodeJob(String json){job=Job();cJSON*r=cJSON_Parse(json.c_str());if(!r){failure="Manifesto invalido.";return false;}String format=str(r,"format");job.uiVersion=number(r,"uiVersion");job.uiSignature=number(r,"uiSignature");job.hasMaintenance=cJSON_GetObjectItem(r,"maintenance")!=nullptr;bool maintenanceOk=!job.hasMaintenance||(format=="drive-sd-update-v2"&&number(r,"maintenanceProtocol")==1&&job.uiVersion>=3000&&parsePayload(r,"maintenance",job.maintenance)&&MaintenancePolicy::sizeOk(job.maintenance.size));bool ok=(format=="drive-sd-update-v1"||format=="drive-sd-update-v2")&&String(str(r,"target"))=="esp32-classic-recovery-v1"&&String(str(r,"nextion"))=="NX4832T035_011"&&job.uiVersion>=2100&&job.uiSignature>0&&parsePayload(r,"firmware",job.firmware)&&parsePayload(r,"ihm",job.hmi)&&SdPolicy::sizeAllowed(job.firmware.size,job.hmi.size)&&maintenanceOk;job.version=str(r,"version");job.hasLibrary=cJSON_GetObjectItem(r,"dtcLibrary")!=nullptr;
 if(job.hasLibrary){auto*l=cJSON_GetObjectItem(r,"dtcLibrary");uint32_t catalog=number(l,"catalogCRC");String dataFormat=str(l,"format");job.libraryCompatible=catalog==DtcCatalog::Signature&&dataFormat=="drive-dtc-library-v1";ok=ok&&parsePayload(r,"dtcLibrary",job.library)&&job.library.size>=DtcDb::HeaderSize&&job.library.size<=8U*1024*1024&&catalog>0&&dataFormat.length()>0&&dataFormat.length()<64;}
 ok=ok&&SdExperience::supported(job.version.c_str());cJSON_Delete(r);if(!ok)failure="Pacote incompativel com este aparelho.";return ok;}

bool loadJob(){File f=SD.open("/drive-update/job.json");if(!f||f.size()>8192){failure="Manifesto de recuperacao ausente/invalido.";return false;}String s=f.readString();return decodeJob(s);}
bool storeJob(String json){File f=SD.open("/drive-update/job.tmp",FILE_WRITE);if(!f)return false;bool ok=f.print(json)==json.length();f.flush();f.close();if(!ok)return false;SD.remove("/drive-update/job.json");return SD.rename("/drive-update/job.tmp","/drive-update/job.json");}
void home(){libraryUpdating=false;if(nativeUi){nHome();return;}screen=Home;header("Atualizacoes");label(16,57,448,24,"Seu DRIVE, sempre atualizado.",MUTED);roundBox(12,92,456,62,CARD);boxText(26,100,428,44,homeStatus.length()?homeStatus:(settings.getString("token","").length()?"Busque a atualizacao mais recente.":"Servico indisponivel. Contate o suporte."),FG,CARD);button(12,174,456,42,"Buscar atualizacoes");button(12,224,456,38,"Trocar rede");button(12,270,456,38,"Voltar ao painel");}
void noUpdates(){libraryOnly=false;working=false;releaseCount=0;pendingManifest="";homeStatus="Nenhuma atualizacao disponivel. Seu DRIVE esta atualizado.";home();}
void networksPage(){if(nativeUi){nNetworks();return;}screen=Networks;header("Conexao Wi-Fi");label(16,50,355,22,"Selecione a rede para continuar",MUTED);label(395,50,73,22,"2.4 GHz",ORANGE);for(unsigned row=0;row<RecoveryLayout::Rows&&listOffset+(int)row<networks;++row){int i=listOffset+row,rssi=cachedWifi[i].rssi;int bars=rssi>=-55?4:rssi>=-67?3:rssi>=-78?2:1;drawListRow(row,cachedWifi[i].ssid.length()?cachedWifi[i].ssid:"Rede oculta","",true,bars,cachedWifi[i].locked);}if(networks<=0)label(20,104,440,96,scanRequested?"Buscando redes...":"Nenhuma rede encontrada. Tente buscar novamente.",MUTED);button(12,270,220,40,"Voltar");button(244,270,224,40,networks>0?"Mais redes":"Buscar novamente");}
void showNetworks(){if(networkGate.busy&&networkRequest&&networkRequest->kind==NetworkJobs::Scan){networksPage();return;}cancelNetwork();scanRequested=true;auto*r=new(std::nothrow) NetworkJobs::Request;if(!r){showError("Sem memoria para buscar redes.");return;}r->kind=NetworkJobs::Scan;r->flow=NetworkJobs::ScanDone;listOffset=0;networksPage();submitNetwork(r);}
void paintKey(unsigned n,bool active=false){if(nativeUi)return;auto r=RecoveryLayout::key(n);uint16_t bg=active?ORANGE:CARD;roundBox(r.x,r.y,r.w,r.h,bg,5);boxText(r.x+5,r.y+2,r.w-10,r.h-4,String(RecoveryLayout::character(keyPage,n)),active?BG:FG,bg,1,1);}
void keyboardInput(){if(nativeUi){nInput();return;}cmd("fill 20,78,342,26,"+String(CARD));String shown;if(passwordVisible)shown=input;else for(unsigned i=0;i<input.length();i++)shown+='*';if(shown.length()>27)shown=shown.substring(shown.length()-27);boxText(22,78,334,26,shown,FG,CARD,1);label(393,48,75,22,String(input.length())+"/63",MUTED);auto r=RecoveryLayout::Show;roundBox(r.x,r.y,r.w,r.h,CARD,5);boxText(r.x+5,r.y+2,r.w-10,r.h-4,passwordVisible?"Ocultar":"Mostrar",ORANGE,CARD,0,1);}
void keyboardKeys(){if(nativeUi){nKeys();return;}cmd("fill 12,114,456,164,"+String(BG));for(unsigned n=0;n<RecoveryLayout::Keys;++n)paintKey(n);auto control=[&](RecoveryLayout::Rect r,String text,bool active=false){uint16_t bg=active?ORANGE:CARD;roundBox(r.x,r.y,r.w,r.h,bg,5);boxText(r.x+5,r.y+2,r.w-10,r.h-4,text,active?BG:FG,bg,0,1);};control(RecoveryLayout::Shift,keyPage<2?(keyPage==1?"abc":"ABC"):"#+=",keyPage==1);control(RecoveryLayout::Erase,"Apagar");control(RecoveryLayout::Symbols,keyPage<2?"123 #+":keyPage==2?"Mais #+":"ABC");control(RecoveryLayout::Space,"Espaco");control(RecoveryLayout::Clear,"Limpar");}
void keyboard(){if(nativeUi){nKeyboard();return;}screen=Keyboard;header("Senha do Wi-Fi");String caption=chosenSsid;if(caption.length()>34)caption=caption.substring(0,31)+"...";label(16,48,374,22,caption,MUTED);roundBox(12,74,456,34,CARD);keyboardInput();keyboardKeys();auto a=RecoveryLayout::Cancel,b=RecoveryLayout::Connect;button(a.x,a.y,a.w,a.h,"Cancelar");button(b.x,b.y,b.w,b.h,"Conectar");}
void keyboardTap(int x,int y){int a=RecoveryLayout::action(x,y);if(a<0)return;if(a<(int)RecoveryLayout::Keys){if(input.length()<63)input+=RecoveryLayout::character(keyPage,a);paintKey(a,true);pressedKey=a;keyHighlightUntil=millis()+100;keyboardInput();return;}if(a==RecoveryLayout::ToggleCase){keyPage=keyPage==0?1:keyPage==1?0:keyPage==2?3:2;keyboardKeys();}else if(a==RecoveryLayout::ToggleSymbols){keyPage=keyPage<2?2:keyPage==2?3:0;keyboardKeys();}else if(a==RecoveryLayout::Backspace){if(input.length())input.remove(input.length()-1);keyboardInput();}else if(a==RecoveryLayout::InsertSpace){if(input.length()<63)input+=' ';keyboardInput();}else if(a==RecoveryLayout::ClearInput){input="";keyboardInput();}else if(a==RecoveryLayout::ToggleVisible){passwordVisible=!passwordVisible;keyboardInput();}else if(a==RecoveryLayout::CancelInput){input="";passwordVisible=false;networksPage();}else if(a==RecoveryLayout::ConnectWifi){if(settings.putString("ssid",chosenSsid)!=chosenSsid.length()||settings.putString("wifi",input)!=input.length()){showError("Falha salvando rede.");return;}input="";passwordVisible=false;if(settings.getUChar("phase",0)==5){recover();return;}beginBrowse();}}
void versions(){if(nativeUi){nVersions();return;}screen=Versions;header("Atualizar o DRIVE");label(16,50,450,22,"Selecione uma versao",MUTED);for(unsigned row=0;row<RecoveryLayout::Rows&&listOffset+(int)row<releaseCount;++row){int i=listOffset+row;drawListRow(row,releases[i].tag,SdExperience::same(releases[i].tag.c_str(),settings.getString("fwVersion","").c_str())?"Atual":"");}if(!releaseCount)label(20,104,440,96,"Nenhuma atualizacao disponivel no momento.",MUTED);button(12,270,220,40,"Voltar");button(244,270,224,40,releaseCount>4?"Mais versoes":"Buscar novamente");}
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
void startPanel(){if(!SdPolicy::canExit((SdPolicy::Phase)settings.getUChar("phase",0))){showError("Instalacao pendente. Recupere antes de abrir o painel.");return;}auto*p=esp_partition_find_first(ESP_PARTITION_TYPE_APP,ESP_PARTITION_SUBTYPE_APP_OTA_0,"drive");esp_app_desc_t desc;if(!p||esp_ota_get_partition_description(p,&desc)!=ESP_OK||esp_ota_set_boot_partition(p)!=ESP_OK){showError("Painel ausente. Conclua a instalacao.");return;}progress("Voltando ao painel...");display.flush();Preferences panel;panel.begin("ep-bt",false);bool saved=panel.putBool("wifi_return",true)==1;saved=(panel.putBool("nxpermit",false)==1)&&saved; saved=(panel.putBool("nxbridge",false)==1)&&saved;saved=(panel.putBool("nxconfirm",false)==1)&&saved;saved=(panel.putBool("resume_bt",true)==1)&&saved;panel.end();if(!saved||!phase(SdPolicy::Idle)){showError("Falha finalizando registro da atualizacao.");return;}cmd("sendxy=0");display.flush();ESP.restart();}
void recover(){
 working=true;uint8_t stage=settings.getUChar("phase",0);
 if(!SdPolicy::knownPhase(stage)){working=false;showError("Registro de atualizacao invalido. Recuperacao por USB necessaria.");return;}
 if(!mounted||!loadJob()){working=false;showError(mounted?failure:"Insira o cartao da atualizacao e tente novamente.");return;}
 if(!readPlan()){working=false;showError("Plano de instalacao ausente. Recupere pelo USB.");return;}
 if(stage==SdPolicy::MaintenanceWritten){if(!job.hasMaintenance||!maintenanceMatches()||!phase(SdPolicy::Complete)){working=false;showError("Atualizador novo nao confirmou a gravacao.");return;}working=false;finishWithLibrary();return;}
 if(stage==SdPolicy::InstallingMaintenance){if(!handoffMaintenance()){working=false;showError(failure);}return;}
 if(stage==5){if(LatestPolicy::decide(job.version.c_str(),settings.getString("fwVersion","").c_str(),RECOVERY_BUILD_VERSION)==LatestPolicy::NoUpdate){if(!phase(SdPolicy::Idle)){working=false;showError("Falha descartando atualizacao antiga.");return;}working=false;homeStatus="Busque a atualizacao mais recente.";home();return;}beginBrowse(true);return;}
 if(stage==SdPolicy::Complete){working=false;finishWithLibrary();return;}
 if(!payloadsChecked){beginFileVerification();return;}payloadsChecked=false;
 stage=settings.getUChar("phase",0);
 if(stage==SdPolicy::Downloaded||stage==SdPolicy::InstallingHmi){
  if(plan.hmi){if(!phase(SdPolicy::InstallingHmi)||(progress("Instalando atualizacao da tela..."),!installHmi())){working=false;showError(failure);return;}uint32_t version=0,signature=0;if(!displayValue("ui",version)||!displayValue("uisig",signature)||version!=job.uiVersion||signature!=job.uiSignature){working=false;showError("A IHM instalada nao confirmou sua identidade.");return;}observedUiVersion=version;observedUiSignature=signature;observedUiKnown=true;nativeUi=(version==3000&&signature==142362082)||(version==3001&&signature==142362083)||(version==3002&&signature==142362084)||(version==3003&&signature==142362085);if(settings.putString("hmiSha",job.hmi.hash)!=job.hmi.hash.length()||settings.putUInt("hmiSig",signature)!=4){working=false;showError("Falha registrando identidade da IHM.");return;}}
  if(!phase(SdPolicy::InstallingEsp)){working=false;showError("Falha salvando etapa de instalacao.");return;}
 }
 if(settings.getUChar("phase",0)==SdPolicy::InstallingEsp){if(plan.firmware&&(progress("Instalando atualizacao do sistema..."),!installEsp())){working=false;showError(failure);return;}if(plan.maintenance){if(!handoffMaintenance()){working=false;showError(failure);}return;}if(!phase(SdPolicy::Complete)){working=false;showError("Falha confirmando instalacao.");return;}}
 working=false;finishWithLibrary();
}
void chooseRelease(unsigned index){if(index>=(unsigned)releaseCount)return;auto*r=new(std::nothrow) NetworkJobs::Request;if(!r){showError("Sem memoria para consultar versao.");return;}r->kind=NetworkJobs::Json;r->flow=NetworkJobs::ManifestDone;r->url=releases[index].manifest;r->expectedVersion=releases[index].tag;r->manifestHash=releases[index].manifestHash;r->manifestSize=releases[index].manifestSize;r->limit=8192;progress("Consultando a versao...");submitNetwork(r);}

void tap(int x,int y){
 if(networkGate.busy){
  uint8_t phaseNow=settings.getUChar("phase",0);
  if(!SdPolicy::canExit((SdPolicy::Phase)phaseNow))return;
  if(screen==Progress&&RecoveryLayout::hit(RecoveryLayout::ProgressBack,x,y)){cancelToHome();return;}
  if(screen==Progress&&RecoveryLayout::hit(RecoveryLayout::ChangeNetwork,x,y)){cancelNetwork();working=false;showNetworks();return;}
  if(screen==Networks){
   if(RecoveryLayout::hit(RecoveryLayout::FooterLeft,x,y)){cancelNetwork();working=false;home();return;}
   if(RecoveryLayout::hit(RecoveryLayout::FooterRight,x,y)){if(networks>0){listOffset=listOffset+4<networks?listOffset+4:0;networksPage();}return;}
   int row=RecoveryLayout::rowAt(x,y);if(row>=0&&listOffset+row<networks){String selected=cachedWifi[listOffset+row].ssid;if(selected.isEmpty())return;cancelNetwork();working=false;chosenSsid=selected;input="";passwordVisible=false;keyPage=0;keyboard();}return;
  }
  return;
 }
 if(working)return;
 if(screen==Summary){if(RecoveryLayout::hit(RecoveryLayout::FooterLeft,x,y)||RecoveryLayout::hit(RecoveryLayout::FooterRight,x,y)){if(RecoveryLayout::hit(RecoveryLayout::FooterLeft,x,y)){pendingManifest="";home();}else{if(libraryOnly){if(pendingManifest.isEmpty()||!storeJob(pendingManifest)||!savePlan()||!phase(SdPolicy::Complete)){showError("Biblioteca pendente: falha preparando recuperacao.");return;}pendingManifest="";beginLibrarySync();return;}if(pendingManifest.isEmpty()||!phase(SdPolicy::Idle)||!storeJob(pendingManifest)||!savePlan()||!phase(5)){showError("Falha ao preparar recuperacao no SD/NVS.");return;}pendingManifest="";recover();}}}
 else if(screen==Home){if(RecoveryLayout::hit({12,174,456,42},x,y)){if(!mounted){showError("Insira um cartao FAT32 e tente novamente.");return;}if(settings.getString("ssid","").isEmpty()){showNetworks();return;}beginBrowse();}else if(RecoveryLayout::hit({12,224,456,38},x,y))showNetworks();else if(RecoveryLayout::hit({12,270,456,38},x,y))startPanel();}
 else if(screen==Networks){if(RecoveryLayout::hit(RecoveryLayout::FooterLeft,x,y)||RecoveryLayout::hit(RecoveryLayout::FooterRight,x,y)){if(RecoveryLayout::hit(RecoveryLayout::FooterLeft,x,y))home();else if(networks<=0)showNetworks();else{listOffset=listOffset+4<networks?listOffset+4:0;networksPage();}return;}int row=RecoveryLayout::rowAt(x,y);if(row>=0&&listOffset+row<networks){chosenSsid=cachedWifi[listOffset+row].ssid;if(chosenSsid.isEmpty())return;input="";passwordVisible=false;keyPage=0;keyboard();}}
 else if(screen==Keyboard)keyboardTap(x,y);
 else if(screen==Versions){if(RecoveryLayout::hit(RecoveryLayout::FooterLeft,x,y)||RecoveryLayout::hit(RecoveryLayout::FooterRight,x,y)){if(RecoveryLayout::hit(RecoveryLayout::FooterLeft,x,y))home();else if(releaseCount>4){listOffset=listOffset+4<releaseCount?listOffset+4:0;versions();}else beginBrowse();}else{int row=RecoveryLayout::rowAt(x,y);if(row>=0&&listOffset+row<releaseCount)chooseRelease(listOffset+row);}}
 else if(screen==Error&&RecoveryLayout::hit(RecoveryLayout::ErrorNetwork,x,y)&&(settings.getUChar("phase",0)==0||settings.getUChar("phase",0)==5||(libraryUpdating&&settings.getUChar("phase",0)==4))){showNetworks();}
 else if(screen==Error&&(RecoveryLayout::hit(RecoveryLayout::FooterLeft,x,y)||RecoveryLayout::hit(RecoveryLayout::FooterRight,x,y))){if(RecoveryLayout::hit(RecoveryLayout::FooterRight,x,y)&&SdPolicy::canExit((SdPolicy::Phase)settings.getUChar("phase",0)))startPanel();else{if(!mounted)mounted=SD.begin(27,SPI,NetworkJobs::cardClock);if(settings.getUChar("phase",0))recover();else if(settings.getString("token","").isEmpty())home();else if(settings.getString("ssid","").isEmpty())showNetworks();else beginBrowse();}}
 else if(screen==Done&&RecoveryLayout::hit(RecoveryLayout::ChangeNetwork,x,y))startPanel();
}
#include "NetworkUi.h"

void usb(){static String line;while(Serial.available()){char c=Serial.read();if(c=='\n'){line.trim();if(line=="OTA:STATUS"||line=="PC:HELLO"||line=="PC:PING"){Serial.printf("OTA RECOVERY token=%u phase=%u SD=%u\n",settings.getString("token","").length()?1:0,settings.getUChar("phase",0),mounted);}else if(networkOutstanding){Serial.println("OTA OCUPADO; aguarde antes de alterar configuracoes.");}else if(!recoveryConsoleReady){Serial.println("OTA INICIANDO; aguarde para comandos de gravacao.");}else if(line.startsWith("OTA:TOKEN:")){String token=line.substring(10);bool valid=token.length()>=20&&token.length()<=255;for(unsigned i=0;i<token.length();++i)if(token[i]<33||token[i]>126)valid=false;if(valid&&settings.putString("token",token)==token.length())Serial.println("OTA TOKEN SALVO");else Serial.println("OTA TOKEN NAO SALVO");for(unsigned i=0;i<token.length();++i)token.setCharAt(i,0);if(settings.getUChar("phase",0))showError("Token cadastrado. Toque Tentar novamente.");else home();}else if(line=="OTA:FORMAT"){if(settings.getUChar("phase",0)!=0){Serial.println("OTA FORMAT BLOQUEADO: instalacao pendente");}else{SD.end();mounted=SD.begin(27,SPI,400000,"/sd",5,true);if(mounted){SD.mkdir("/drive-update");File test=SD.open("/drive-update/write-test.tmp",FILE_WRITE);bool good=test&&test.print("DRIVE-SD-TEST")==13;test.flush();test.close();File check=SD.open("/drive-update/write-test.tmp");good=good&&check.readString()=="DRIVE-SD-TEST";check.close();SD.remove("/drive-update/write-test.tmp");Serial.printf("OTA FORMAT SD=1 teste=%u bytes=%llu\n",good,(unsigned long long)SD.totalBytes());}else Serial.println("OTA FORMAT SD=0: cartao nao acessivel");home();}}else if(line=="OTA:STATUS")Serial.printf("OTA RECOVERY token=%u phase=%u SD=%u\n",settings.getString("token","").length()?1:0,settings.getUChar("phase",0),mounted);for(unsigned i=0;i<line.length();++i)line.setCharAt(i,0);line="";}else if(c!='\r'){if(line.length()<280)line+=c;else{line="";Serial.println("OTA COMANDO LONGO RECUSADO");}}}}
void setup(){
 Serial.begin(115200);settings.begin("drive-ota",false);bool fastEntry=esp_reset_reason()==ESP_RST_SW&&settings.getBool("fastEntry",false);settings.remove("fastEntry");display.begin(115200,SERIAL_8N1,16,17);for(unsigned i=0;i<(fastEntry?0U:24U);i++){usb();delay(50);}cmd("bkcmd=0");cmd("sleep=0");cmd("tm0.en=0");cmd("tsw 255,0");cmd("sendxy=1");
 uint32_t observedUi=0,observedSig=0;nativeUi=displayValue("ui",observedUi)&&displayValue("uisig",observedSig)&&((observedUi==3000&&observedSig==142362082)||(observedUi==3001&&observedSig==142362083)||(observedUi==3002&&observedSig==142362084)||(observedUi==3003&&observedSig==142362085));
 observedUiVersion=observedUi;observedUiSignature=observedSig;observedUiKnown=observedSig!=0;
 uint32_t theme=0;if(displayValue("theme",theme)&&theme<5){uiTheme=theme;const uint16_t accents[]={64448,14047,2016,65535,42325};ORANGE=accents[theme];}
 SPI.begin(18,19,23,27);NetworkJobs::cardClock=SdClockPolicy::validated(settings.getUInt("sdClock",SdClockPolicy::Default));Serial.printf("OTA SD: iniciando SPI clock=%lu\n",(unsigned long)NetworkJobs::cardClock);mounted=SD.begin(27,SPI,NetworkJobs::cardClock);if(mounted)SD.mkdir("/drive-update");Serial.printf("OTA SD: montagem=%u\n",mounted?1:0);WiFi.mode(WIFI_STA);
 recoveryConsoleReady=true;usb();if(!NetworkJobs::begin()){showError("Sem memoria para iniciar a rede.");return;}if(settings.getUChar("phase",0))recover();else home();
}
void loop(){
 if(screen==Keyboard&&pressedKey>=0&&(int32_t)(millis()-keyHighlightUntil)>=0){paintKey(pressedKey);pressedKey=-1;}
 usb();networkTick();static DisplayTiming::FrameReader reader;
 while(display.available()){
  int x=0,y=0;bool down=false;uint8_t page=0;auto event=reader.feed(display.read(),x,y,down,page);
  if(event==DisplayTiming::FrameReader::Page){DisplayTiming::Sample sample;if(displayTrace.ack(page,sample))Serial.printf("OTA TELA: pagina=%u telaMs=%lu comandos=%lu\n",page,(unsigned long)(millis()-sample.at),(unsigned long)sample.commands);}
  else if(event==DisplayTiming::FrameReader::Overflow){nativeCache.invalidate();Serial.println("OTA TELA: buffer de comandos cheio");}
  else if(event==DisplayTiming::FrameReader::Touch&&!down){uint32_t at=millis();Screen before=screen;displayTrace.click(at);tap(x,y);displayTrace.endClick();if(before!=Keyboard)Serial.printf("OTA TOQUE: tela=%u nativa=%u processamentoMs=%lu redeOcupada=%u\n",(unsigned)before,nativeUi?1:0,(unsigned long)(millis()-at),networkGate.busy?1:0);}
 }
 if(nativeUi&&screen!=Keyboard&&!working&&nativePageId!=255&&displayTrace.submit(millis(),nativePageId))cmd("sendme");
 delay(2);
}
