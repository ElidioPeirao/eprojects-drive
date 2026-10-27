#include <assert.h>
#include <stdio.h>
#include "../firmware/NextionBluetooth/ConnectionFlow.h"
#include "../firmware/NextionBluetooth/SensorBackoff.h"
#include "../firmware/NextionBluetooth/DtcParser.h"
#include "../firmware/NextionBluetooth/PanelExperience.h"
typedef struct {AlertRule alerts[ALERT_COUNT];uint16_t shiftRpm;uint8_t accent,day,night,nightMode,compact,order[30];uint8_t reserved[3];} LegacyExperience;
typedef struct {uint32_t magic,version;LegacyExperience slots[EXPERIENCE_SLOTS];uint32_t checksum;} LegacyStore;
int main(void){
 assert(sizeof(LegacyStore)==sizeof(ExperienceStore));
 ExperienceStore now,old,loaded;experienceInit(&now);assert(now.version==2);experienceSeal(&now);assert(experienceValid(&now));
 LegacyStore past={0};past.magic=now.magic;past.version=1;
 for(unsigned i=0;i<EXPERIENCE_SLOTS;++i){memcpy(&past.slots[i],&now.slots[i],sizeof(LegacyExperience));past.slots[i].order[0]=7;past.slots[i].order[7]=0;memset(past.slots[i].reserved,0,3);}
 past.checksum=driveHash(&past,(unsigned)((uint8_t*)&past.checksum-(uint8_t*)&past));memcpy(&old,&past,sizeof(old));
 assert(experienceLoad(&loaded,&old)&&experienceValid(&loaded));for(unsigned i=0;i<EXPERIENCE_SLOTS;++i)assert(loaded.slots[i].order[0]==7&&loaded.slots[i].order[7]==0&&loaded.slots[i].order[30]==30);
 memcpy(&old,&past,sizeof(old));old.slots[0].day=0;assert(!experienceLoad(&loaded,&old));
 uint32_t maps[3]={0xffffffff,0xffffffff,0xffffffff};assert(!(signalCapabilities(maps,7)&(1UL<<30)));assert(signalKnown(0)&(1UL<<30));
 int32_t value=123;assert(!signalDecode("410000000000",30,&value)&&value==123);char out[24];signalFormat(13,350,out,sizeof(out));assert(!strcmp(out,"3.50"));signalFormat(16,4500,out,sizeof(out));assert(!strcmp(out,"450.0"));
 BootReconnect c;reconnectBegin(&c,100,0);assert(!reconnectExpired(&c,99999));reconnectBegin(&c,100,1);assert(!reconnectExpired(&c,5099)&&reconnectExpired(&c,5100));reconnectBegin(&c,0xfffffff0,1);assert(!reconnectExpired(&c,4983)&&reconnectExpired(&c,4984));
 SensorBackoff b={0};assert(sensorReadyMask(&b,0)==ALL_SIGNAL_MASK);sensorObserve(&b,3,0,100);assert(!(sensorReadyMask(&b,2099)&8)&&(sensorReadyMask(&b,2100)&8));assert(sensorReadyMask(&b,101)&3);sensorObserve(&b,3,0,2100);assert(!(sensorReadyMask(&b,7099)&8)&&(sensorReadyMask(&b,7100)&8));sensorObserve(&b,3,0,7100);assert(!(sensorReadyMask(&b,22099)&8)&&(sensorReadyMask(&b,22100)&8));sensorObserve(&b,3,1,22100);assert(sensorReadyMask(&b,22100)&8);
 sensorObserve(&b,2,0,0xfffffff0);assert(!(sensorReadyMask(&b,1983)&4)&&(sensorReadyMask(&b,1984)&4));
 DtcResult d;dtcParse("04\r44\r>",4,0,&d);assert(d.positive==1&&!d.negative&&!d.malformed);dtcParse("7F0411\r",4,0,&d);assert(!d.positive&&d.negative&&d.unsupported);dtcParse("OK\r",4,0,&d);assert(!d.positive);dtcParse("410C0000\r",4,0,&d);assert(!d.positive);dtcParse("44\r7F0422\r",4,0,&d);assert(d.positive&&d.negative);
 puts("PASS: migracao 1.0.17 preserva tamanho/ordem; oleo nao inventa PID; pressao em bar; reconexao 5s/rollover; recuo seletivo; ACK 44 e rejeicoes.");
}
