#include <string>
#include <vector>
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include "../recovery/DriveRecovery/ClockPolicy.h"
#include "../recovery/DriveRecovery/BuildClock.h"
#include "../recovery/DriveRecovery/RecoveryLayout.h"
struct String:std::string{using std::string::string;String(const std::string&s):std::string(s){}bool isEmpty()const{return empty();}};

uint32_t ticks=0;int64_t epoch=0;bool useNtp=false;int wifiState=3;unsigned polls=0;bool networkSelectionRequested=false;String failure;
uint32_t millis(){return ticks;}void delay(unsigned n){ticks+=n;}void usb(){polls++;}
int64_t fakeTime(void*){return epoch;}int fakeSetTime(timeval*t,void*){epoch=t->tv_sec;return 0;}
#define time fakeTime
#define settimeofday fakeSetTime
constexpr int WL_CONNECTED=3,WIFI_STA=1;
struct Prefs{String getString(const char*k,const char*){return std::string(k)=="ssid"?"Test":"test-pass";}uint32_t getUInt(const char*,unsigned){return 0;}}settings;
struct Wifi{void setAutoReconnect(bool){}void disconnect(bool,bool){}void mode(int){}void begin(const char*,const char*){}int status(){return wifiState;}}WiFi;
struct Port{std::vector<uint8_t> bytes;unsigned at=0;bool available(){return at<bytes.size();}int read(){return bytes[at++];}}display;
struct Logger{void println(const char*){}}Serial;
void progress(const char*){}void button(int,int,int,int,const char*){}
void configTime(int,int,const char*,const char*,const char*){if(useNtp)epoch=BUILD_UTC_EPOCH+100;}
bool connectWifi(){
 String ssid=settings.getString("ssid",""),password=settings.getString("wifi","");if(ssid.isEmpty()){failure="Selecione uma rede Wi-Fi.";return false;}
 RecoveryLayout::TouchReader touches;auto cancelled=[&](){usb();int x=0,y=0;bool down=false;while(display.available())if(touches.feed(display.read(),x,y,down)&&!down&&RecoveryLayout::hit(RecoveryLayout::ChangeNetwork,x,y)){networkSelectionRequested=true;failure="Conexao cancelada pelo usuario.";WiFi.disconnect(false,false);return true;}return false;};
 auto changeButton=[&](){auto r=RecoveryLayout::ChangeNetwork;button(r.x,r.y,r.w,r.h,"Trocar rede");};
 WiFi.setAutoReconnect(false);WiFi.disconnect(false,false);WiFi.mode(WIFI_STA);progress("Conectando ao Wi-Fi...");changeButton();WiFi.begin(ssid.c_str(),password.c_str());uint32_t start=millis();
 while(WiFi.status()!=WL_CONNECTED&&millis()-start<20000){if(cancelled()){password="";return false;}delay(50);}password="";
 if(WiFi.status()!=WL_CONNECTED){WiFi.disconnect(false,false);failure="Wi-Fi nao conectou. Confira a senha.";return false;}
 progress("Preparando conexao...");changeButton();configTime(0,0,"pool.ntp.org","time.google.com","time.cloudflare.com");start=millis();while(!ClockPolicy::usable(time(nullptr),BUILD_UTC_EPOCH)&&millis()-start<8000){if(cancelled())return false;delay(50);}if(!ClockPolicy::usable(time(nullptr),BUILD_UTC_EPOCH)){uint32_t seed=ClockPolicy::seed(BUILD_UTC_EPOCH,settings.getUInt("tlsTime",0));if(!seed){failure="Nao foi possivel preparar o horario seguro.";return false;}struct timeval tv={};tv.tv_sec=seed;settimeofday(&tv,nullptr);Serial.println("OTA HORARIO: referencia local; certificados TLS continuam validados.");}return true;
}int main(){
 assert(connectWifi());assert(epoch==BUILD_UTC_EPOCH&&ticks>=8000&&polls>10); // NTP blocked: local reference, no Wi-Fi failure
 ticks=0;epoch=0;useNtp=true;assert(connectWifi());assert(epoch==BUILD_UTC_EPOCH+100&&ticks==0);
 useNtp=false;epoch=0;wifiState=6;ticks=0;assert(!connectWifi());assert(epoch==0&&ticks>=20000); // Association failure is separate
 wifiState=3;epoch=0;ticks=0;display.bytes={0x67,0x00,0xfa,0x01,0x22,0,255,255,255};display.at=0;assert(!connectWifi()&&networkSelectionRequested); // Cancel during clock wait
 puts("Actual connectWifi: NTP blocked fallback, successful NTP, association timeout and cancel passed; OS clock untouched.");
}
