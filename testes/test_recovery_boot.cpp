#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string>
#include "../recovery/DriveRecovery/SdClockPolicy.h"
using String=std::string;
bool warmFlag=false,softReset=true;unsigned delayMs=0,
phaseValue=0,homeCalls=0,recoverCalls=0,networkCalls=0,usbCalls=0;
bool saved=true,recoveryConsoleReady=false,nativeUi=false,mounted=false;unsigned uiTheme=0;uint16_t ORANGE=0;
struct Port{template<class...T>void begin(T...args){}template<class...T>void printf(const char*,T...args){}};Port Serial,display;
constexpr int ESP_RST_SW=3;int esp_reset_reason(){return softReset?ESP_RST_SW:1;}
struct Prefs{bool getBool(const char*,bool){return warmFlag;}void remove(const char*){warmFlag=false;}bool begin(const char*,bool){return true;}unsigned getUChar(const char*,unsigned){return phaseValue;}unsigned getUInt(const char*,unsigned def){return def;}String getString(const char*,const char*){return saved?"saved":"";}}settings;
struct Spi{void begin(int,int,int,int){}}SPI;
struct Disk{template<class T>bool begin(int,T&,int){return true;}void mkdir(const char*){}}SD;
struct Wifi{void mode(int){}}WiFi;
constexpr int SERIAL_8N1=0,WIFI_STA=1;
void delay(unsigned n){delayMs+=n;}void usb(){usbCalls++;}void cmd(const char*){}bool displayValue(const char*,uint32_t&){return false;}
void home(){homeCalls++;}void recover(){recoverCalls++;}void showNetworks(){networkCalls++;}bool connectWifi(){networkCalls++;return true;}bool fetchVersions(){networkCalls++;return true;}void showError(const String&){}String failure;
namespace NetworkJobs {unsigned cardClock=4000000;bool begin(){return true;}}
uint32_t observedUiVersion=0,observedUiSignature=0;bool observedUiKnown=false;
void setup(){
 Serial.begin(115200);settings.begin("drive-ota",false);bool fastEntry=esp_reset_reason()==ESP_RST_SW&&settings.getBool("fastEntry",false);settings.remove("fastEntry");display.begin(115200,SERIAL_8N1,16,17);for(unsigned i=0;i<(fastEntry?0U:24U);i++){usb();delay(50);}cmd("bkcmd=0");cmd("sleep=0");cmd("tm0.en=0");cmd("tsw 255,0");cmd("sendxy=1");
 uint32_t observedUi=0,observedSig=0;nativeUi=displayValue("ui",observedUi)&&displayValue("uisig",observedSig)&&((observedUi==3000&&observedSig==142362082)||(observedUi==3001&&observedSig==142362083)||(observedUi==3002&&observedSig==142362084)||(observedUi==3003&&observedSig==142362085));
 observedUiVersion=observedUi;observedUiSignature=observedSig;observedUiKnown=observedSig!=0;
 uint32_t theme=0;if(displayValue("theme",theme)&&theme<5){uiTheme=theme;const uint16_t accents[]={64448,14047,2016,65535,42325};ORANGE=accents[theme];}
 SPI.begin(18,19,23,27);NetworkJobs::cardClock=SdClockPolicy::validated(settings.getUInt("sdClock",SdClockPolicy::Default));Serial.printf("OTA SD: iniciando SPI clock=%lu\n",(unsigned long)NetworkJobs::cardClock);mounted=SD.begin(27,SPI,NetworkJobs::cardClock);if(mounted)SD.mkdir("/drive-update");Serial.printf("OTA SD: montagem=%u\n",mounted?1:0);WiFi.mode(WIFI_STA);
 recoveryConsoleReady=true;usb();if(!NetworkJobs::begin()){showError("Sem memoria para iniciar a rede.");return;}if(settings.getUChar("phase",0))recover();else home();
}
int main(){for(phaseValue=0;phaseValue<8;phaseValue++)for(int v=0;v<2;v++){saved=v;homeCalls=recoverCalls=networkCalls=usbCalls=0;recoveryConsoleReady=false;setup();assert(recoveryConsoleReady&&usbCalls>=25);assert(networkCalls==0);assert(homeCalls==(phaseValue==0));assert(recoverCalls==(phaseValue!=0));}
 for(int reset=0;reset<2;reset++){softReset=reset;phaseValue=0;warmFlag=true;delayMs=usbCalls=0;setup();assert(!warmFlag&&delayMs==(reset?0u:1200u));}
 puts("Actual recovery setup: idle boot never connects/scans Wi-Fi; saved/empty credentials and pending phases passed.");}
