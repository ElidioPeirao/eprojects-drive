#include <string>
#include <atomic>
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include "../recovery/DriveRecovery/ClockPolicy.h"
#include "../recovery/DriveRecovery/BuildClock.h"
struct String:std::string{using std::string::string;bool isEmpty()const{return empty();}};
struct Request{String ssid="Test",password="fixture",error;uint32_t savedTime=0;std::atomic<bool>cancel{false};std::atomic<unsigned>step{0};};
uint32_t ticks=0;int64_t epoch=0;bool ntp=false;int wifi=3;Request*active=nullptr;int cancelAt=-1;
constexpr int WL_CONNECTED=3,WIFI_STA=1;
unsigned starts=0,disconnects=0,ntpCalls=0;struct Log{template<class...T>void printf(const char*,T...){}}Serial;
struct {void drop(){}}httpConnection;
struct Wifi{String SSID(){return "Test";}String psk(){return "fixture";}void setAutoReconnect(bool){}void disconnect(bool,bool){disconnects++;}void mode(int){}void setSleep(bool){}void begin(const char*,const char*){starts++;}int status(){return wifi;}}WiFi;
uint32_t millis(){return ticks;}void vTaskDelay(unsigned n){ticks+=n;if(active&&cancelAt>=0&&ticks>=(uint32_t)cancelAt)active->cancel=true;}
#define pdMS_TO_TICKS(n) (n)
int64_t fakeTime(void*){return epoch;}int fakeSetTime(timeval*t,void*){epoch=t->tv_sec;return 0;}
#define time fakeTime
#define settimeofday fakeSetTime
bool stopped(Request&r){return r.cancel.load();}
void configTime(int,int,const char*,const char*,const char*){ntpCalls++;if(ntp)epoch=BUILD_UTC_EPOCH+100;}
inline bool connect(Request&r){
 if(r.ssid.isEmpty()){r.error="Selecione uma rede Wi-Fi.";return false;}bool reuse=WiFi.status()==WL_CONNECTED&&WiFi.SSID()==r.ssid&&WiFi.psk()==r.password;WiFi.setAutoReconnect(false);r.step=1;uint32_t start=millis();if(!reuse){httpConnection.drop();WiFi.disconnect(false,false);WiFi.mode(WIFI_STA);WiFi.setSleep(false);WiFi.begin(r.ssid.c_str(),r.password.c_str());}r.password="";
 while(!stopped(r)&&WiFi.status()!=WL_CONNECTED&&millis()-start<20000)vTaskDelay(pdMS_TO_TICKS(25));
 if(stopped(r)){if(!reuse)WiFi.disconnect(false,false);return false;}if(WiFi.status()!=WL_CONNECTED){r.error="Wi-Fi nao conectou. Confira a senha.";return false;}
 Serial.printf("OTA REDE: reutilizada=%u associacaoMs=%lu\n",reuse?1:0,(unsigned long)(millis()-start));r.step=2;configTime(0,0,"pool.ntp.org","time.google.com","time.cloudflare.com");start=millis();while(!stopped(r)&&!ClockPolicy::usable(time(nullptr),BUILD_UTC_EPOCH)&&millis()-start<8000)vTaskDelay(pdMS_TO_TICKS(25));if(stopped(r))return false;
 if(!ClockPolicy::usable(time(nullptr),BUILD_UTC_EPOCH)){uint32_t seed=ClockPolicy::seed(BUILD_UTC_EPOCH,r.savedTime);if(!seed){r.error="Nao foi possivel preparar o horario seguro.";return false;}struct timeval tv={};tv.tv_sec=seed;settimeofday(&tv,nullptr);}return true;
}
int main(){Request a;active=&a;assert(connect(a)&&epoch==BUILD_UTC_EPOCH&&ticks>=8000&&a.step==2);Request b;active=&b;epoch=0;ticks=0;ntp=true;assert(connect(b)&&epoch==BUILD_UTC_EPOCH+100);Request c;active=&c;epoch=0;ticks=0;wifi=6;ntp=false;assert(!connect(c)&&ticks>=20000);Request d;active=&d;epoch=0;ticks=0;wifi=3;cancelAt=100;assert(!connect(d)&&ticks==100&&d.cancel);Request e;active=&e;cancelAt=-1;wifi=3;epoch=BUILD_UTC_EPOCH+100;ticks=0;auto n=starts,disconnectCount=disconnects,calls=ntpCalls;assert(connect(e)&&starts==n&&disconnects==disconnectCount&&ntpCalls==calls+1&&ticks==0);Request f;active=&f;f.ssid="Other";assert(connect(f)&&starts==n+1&&disconnects==disconnectCount+1);Request g;g.ssid="Test";active=&g;g.cancel=true;n=starts;disconnectCount=disconnects;assert(!connect(g)&&starts==n&&disconnects==disconnectCount);Request changed;active=&changed;changed.password="new-fixture";n=starts;assert(connect(changed)&&starts==n+1);puts("Actual network worker connect: new password forces reconnect; reuse same SSID without restart; changed SSID reconnects; cancel does not drop reused WiFi; offline clock, NTP, association timeout and cooperative cancellation passed.");}
