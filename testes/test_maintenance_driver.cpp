#include "mock_sdk/mock.h"
#include "../firmware/NextionBluetooth/MaintenanceInstall.h"
void reset(){flash.assign(factory.size,0);payload.resize(131072);for(unsigned i=0;i<payload.size();i++)payload[i]=(i*17+3)&255;payload[0]=0xe9;payload[1]=4;payload[12]=payload[13]=0;nums.clear();texts.clear();nums["mReady"]=1;nums["mSize"]=payload.size();nums["phase"]=6;texts["mHash"]=digest(payload);selected=running=&mainPart;cutAt=-1;operations=erasures=0;card=true;badReadback=false;}
void finish(){Preferences p;HardwareSerial d;bool restarted=false;try{MaintenanceInstall::attempt(d,p);}catch(Restart&){restarted=true;}assert(restarted);assert(selected==&factory&&nums["phase"]==7);assert(std::equal(payload.begin(),payload.end(),flash.begin()));}
int main(){
 unsigned cases=0;
 for(int cut=0;cut<70;cut++){reset();cutAt=cut;Preferences p;HardwareSerial d;try{MaintenanceInstall::attempt(d,p);}catch(Cut&){assert(selected==&mainPart||std::equal(payload.begin(),payload.end(),flash.begin()));}catch(Restart&){}cutAt=-1;running=&mainPart;finish();++cases;}
 reset();payload[0]=0; texts["mHash"]=digest(payload);{Preferences p;HardwareSerial d;assert(!MaintenanceInstall::attempt(d,p)&&erasures==0);}++cases;
 reset();card=false;{Preferences p;HardwareSerial d;assert(!MaintenanceInstall::attempt(d,p)&&erasures==0&&selected==&mainPart);}++cases;
 reset();payload[100]^=1;{Preferences p;HardwareSerial d;assert(!MaintenanceInstall::attempt(d,p)&&erasures==0);}++cases;
 reset();running=&factory;{Preferences p;HardwareSerial d;assert(!MaintenanceInstall::attempt(d,p)&&erasures==0);}++cases;
 reset();badReadback=true;{Preferences p;HardwareSerial d;assert(!MaintenanceInstall::attempt(d,p)&&selected==&mainPart&&nums["phase"]==6);}badReadback=false;finish();++cases;
 reset();finish();card=false;running=&mainPart;finish();++cases; // verified image can finish without SD
 reset();nums["sdClock"]=1000000;finish();assert(sdFrequency==1000000);++cases;reset();nums["sdClock"]=123;finish();assert(sdFrequency==1000000);++cases;
 reset();nums["sdClock"]=4000000;finish();assert(sdFrequency==1000000);++cases;
 reset();nums["sdClock"]=400000;finish();assert(sdFrequency==400000);++cases;
 printf("Actual maintenance installer: %u reset/missing-card/corruption/wrong-partition/readback scenarios passed (mock flash/crypto).\n",cases);
}
