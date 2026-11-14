#include <string>
#include <map>
#include <vector>
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <algorithm>
#include "../recovery/DriveRecovery/UpdatePolicy.h"
using String=std::string;
std::vector<std::string>events;std::map<std::string,bool>flags;bool prefsWorks=true,putWorks=true,selectWorks=true,partExists=true;unsigned currentPhase=0,errors=0,waitMs=0,prepareCalls=0;int resetReason=3;constexpr int ESP_RST_SW=3;
struct Preferences{bool begin(const char*,bool){return prefsWorks;}void end(){}bool getBool(const char*k,bool def){return flags.count(k)?flags[k]:def;}unsigned putBool(const char*k,bool b){if(!putWorks)return 0;flags[k]=b;events.push_back(k);return 1;}void remove(const char*k){flags.erase(k);}unsigned getUChar(const char*,unsigned){return currentPhase;}}preferences,settings;
struct HardwareSerial{std::string bytes;void print(const char*s){bytes+=s;}void write(int b){bytes+=(char)b;}void flush(bool=true){events.push_back("flush");}}Serial,Hmi,display;
struct Part{unsigned address,size;};using esp_partition_t=Part;Part factory{0x10000,0x140000},mainPart{0x150000,0x1c0000};const Part*selected=&mainPart;
constexpr int ESP_PARTITION_TYPE_APP=0,ESP_PARTITION_SUBTYPE_APP_FACTORY=0,ESP_PARTITION_SUBTYPE_APP_OTA_0=16,ESP_OK=0;
const Part*esp_partition_find_first(int,int,const char*name){if(!partExists)return nullptr;return std::string(name)=="rescue"?&factory:&mainPart;}
int esp_ota_set_boot_partition(const Part*p){if(!selectWorks)return -1;selected=p;return 0;}struct esp_app_desc_t{};int esp_ota_get_partition_description(const Part*,esp_app_desc_t*){return 0;}
struct Restart{};struct ESPType{void restart(){events.push_back("restart");throw Restart();}}ESP;
int esp_reset_reason(){return resetReason;}void delay(unsigned n){waitMs+=n;}
void showError(const char*){errors++;}void progress(const char*s){events.push_back(s);}bool phase(unsigned p){if(!putWorks)return false;currentPhase=p;return true;}void cmd(const char*s){events.push_back(s);}
namespace NxMaintenance{void send(HardwareSerial&,const char*s){events.push_back(s);}void prepare(HardwareSerial&,bool){prepareCalls++;}}
void command(const char*){}void navigate(const char*,int){}
inline bool enterSdUpdater(HardwareSerial&h) {
 const esp_partition_t *recovery=esp_partition_find_first(ESP_PARTITION_TYPE_APP,ESP_PARTITION_SUBTYPE_APP_FACTORY,"rescue");
 if(!recovery||recovery->address!=0x10000||recovery->size!=0x140000)return false;
 Preferences meta;if(!meta.begin("drive-ota",false))return false;
 bool saved=meta.putBool("fastEntry",true)==1;meta.end();if(!saved)return false;
 if(esp_ota_set_boot_partition(recovery)!=ESP_OK)return false;
 h.print("page wifiProgresso");h.write(255);h.write(255);h.write(255);
 for(const char*line:{"tsw 255,0","sendxy=0","tMsg.txt=\"Abrindo atualizacoes...\"","tPct.txt=\"...\"","tEta.txt=\"Aguarde um instante\""}){h.print(line);h.write(255);h.write(255);h.write(255);}
 h.flush(true);Serial.flush();ESP.restart();return true;
}

void startPanel(){if(!SdPolicy::canExit((SdPolicy::Phase)settings.getUChar("phase",0))){showError("Instalacao pendente. Recupere antes de abrir o painel.");return;}auto*p=esp_partition_find_first(ESP_PARTITION_TYPE_APP,ESP_PARTITION_SUBTYPE_APP_OTA_0,"drive");esp_app_desc_t desc;if(!p||esp_ota_get_partition_description(p,&desc)!=ESP_OK||esp_ota_set_boot_partition(p)!=ESP_OK){showError("Painel ausente. Conclua a instalacao.");return;}progress("Voltando ao painel...");display.flush();Preferences panel;panel.begin("ep-bt",false);bool saved=panel.putBool("wifi_return",true)==1;saved=(panel.putBool("nxpermit",false)==1)&&saved; saved=(panel.putBool("nxbridge",false)==1)&&saved;saved=(panel.putBool("nxconfirm",false)==1)&&saved;saved=(panel.putBool("resume_bt",true)==1)&&saved;panel.end();if(!saved||!phase(SdPolicy::Idle)){showError("Falha finalizando registro da atualizacao.");return;}cmd("sendxy=0");display.flush();ESP.restart();}
void mainReturnPath(){
  bool fastReturn=esp_reset_reason()==ESP_RST_SW&&preferences.getBool("wifi_return",false);preferences.remove("wifi_return");
  bool permit=preferences.getBool("nxpermit",false);

  if(fastReturn&&!permit){NxMaintenance::send(Hmi,"sleep=0");}else NxMaintenance::prepare(Hmi,false);
  if(!fastReturn)delay(600);command("bkcmd=0");navigate("bluetooth",0);
}

void reset(){events.clear();flags.clear();Hmi.bytes.clear();prefsWorks=putWorks=selectWorks=partExists=true;factory={0x10000,0x140000};currentPhase=0;errors=waitMs=prepareCalls=0;resetReason=ESP_RST_SW;selected=&mainPart;}
int main(){
 reset();bool restarted=false;try{enterSdUpdater(Hmi);}catch(Restart&){restarted=true;}assert(restarted&&selected==&factory&&flags["fastEntry"]&&Hmi.bytes.find("Abrindo atualizacoes...")!=std::string::npos&&events.back()=="restart"&&waitMs==0);
 for(unsigned fault=0;fault<5;fault++){reset();if(fault==0)partExists=false;if(fault==1)factory.address=0x20000;if(fault==2)prefsWorks=false;if(fault==3)putWorks=false;if(fault==4)selectWorks=false;assert(!enterSdUpdater(Hmi)&&Hmi.bytes.empty()&&selected==&mainPart);}
 reset();restarted=false;try{startPanel();}catch(Restart&){restarted=true;}assert(restarted&&flags["wifi_return"]&&flags["resume_bt"]&&currentPhase==0);assert(std::find(events.begin(),events.end(),"Voltando ao painel...")!=events.end());
 for(unsigned blocked:{2u,3u,6u,7u}){reset();currentPhase=blocked;startPanel();assert(errors==1&&!flags.count("wifi_return"));}
 for(unsigned soft=0;soft<2;soft++)for(unsigned flag=0;flag<2;flag++)for(unsigned permit=0;permit<2;permit++){reset();resetReason=soft?ESP_RST_SW:1;flags["wifi_return"]=flag;flags["nxpermit"]=permit;mainReturnPath();assert(!flags.count("wifi_return"));bool fast=soft&&flag;assert(waitMs==(fast?0u:600u)&&prepareCalls==((fast&&!permit)?0u:1u));}
 puts("Actual handoff: immediate transition frames, durable one-shot flags, flush before reboot; missing partition/NVS/boot-selection failures do not reboot; protected flash phases block exit; warm software return skips baud detection and 600 ms wait, cold/USB paths retained.");
}
