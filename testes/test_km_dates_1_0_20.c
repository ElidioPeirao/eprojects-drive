#include <assert.h>
#include <stdio.h>
#include "../firmware/NextionBluetooth/Odometer.h"
#include "../firmware/NextionBluetooth/ObservedFault.h"
int main(void){
 uint8_t a6[]={0x41,0xa6},uds[]={0x62,0xf4,0xa6},clear[]={0x41,0x31};KilometerReply r;
 kilometerParse("7E8 06 41 A6 00 12 D6 87 00\r7E9 06 41 A6 00 12 D6 80 00\r",3,a6,2,4,&r);assert(!r.malformed&&r.count==2&&r.rows[0].raw==1234567&&r.rows[1].raw==1234560);
 kilometerParse("18DAF110 07 62 F4 A6 00 13 E8 04\r",8,uds,3,4,&r);assert(!r.malformed&&r.count==1&&r.rows[0].raw==1304580&&r.rows[0].ecu==0x18daf110);
 kilometerParse("416B10 41 A6 00 12 D6 87 AA\r",6,a6,2,4,&r);assert(!r.malformed&&r.count==1&&r.rows[0].raw==1234567);
 kilometerParse("7E8 04 41 31 00 F0 00 00 00\r",3,clear,2,2,&r);assert(r.count==1&&r.rows[0].raw==240);
 kilometerParse("7E8 03 7F 22 31 00 00 00 00\rNO DATA\r",3,uds,3,4,&r);assert(!r.count&&r.negative&&r.noData);
 kilometerParse("7E8 06 41 A6 00 00 00 00 00\r",3,a6,2,4,&r);assert(r.count==1&&r.rows[0].raw==0);
 kilometerParse("7E8 06 41 A6 FF FF FF FF 00\r",3,a6,2,4,&r);assert(r.count==1&&r.rows[0].raw==0xffffffffUL);
 const char *wrong[]={"7E8 04 41 31 00 F0 00 00 00\r","7E8 07 62 F4 A6 00 12 D6 87\r","7E8 05 41 A6 00 12 D6 00 00\r","7E8 06 41 A6 00 12 D6\r","7E8 10 0A 41 A6 00 12 D6 87\r7E8 21 00 00 00 00 00 00 00\r"};
 for(unsigned i=0;i<sizeof(wrong)/sizeof(*wrong);++i){kilometerParse(wrong[i],3,a6,2,4,&r);assert(!r.count);}
 char text[40];kilometerFormat(KM_OBD_TOTAL,1234567,text,sizeof(text));assert(!strcmp(text,"123456,7 km"));kilometerFormat(KM_OBD_TOTAL,0,text,sizeof(text));assert(!strcmp(text,"0,0 km"));kilometerFormat(KM_UDS_TOTAL,0xffffffffUL,text,sizeof(text));assert(!strcmp(text,"429496729,5 km"));kilometerFormat(KM_SINCE_CLEAR,240,text,sizeof(text));assert(!strcmp(text,"240 km"));assert(kilometerTotal(KM_OBD_TOTAL)&&kilometerTotal(KM_UDS_TOTAL)&&!kilometerTotal(KM_SINCE_CLEAR)&&!kilometerTotal(KM_WITH_MIL));
 ObservedFaults dates={0};uint32_t day=0,later=0;assert(fleetDay(2026,10,26,&day)&&fleetDay(2026,10,27,&later));
 observedRecord(&dates,0x0300,"7E8",0,day);assert(!observedFind(&dates,0x0300,"7E8")->dated);
 observedRecord(&dates,0x0300,"7E8",1,day);observedRecord(&dates,0x0300,"7E8",1,later);assert(dates.count==1&&observedFind(&dates,0x0300,"7E8")->day==day);
 observedRecord(&dates,0x0300,"7E9",1,later);assert(dates.count==2&&observedFind(&dates,0x0300,"7E9")->day==later);
 observedRecord(&dates,0x0100,"LEGADO",1,36525);assert(!observedFind(&dates,0x0100,"LEGADO")->dated);
 memset(&dates,0,sizeof(dates));assert(!observedFind(&dates,0x0300,"7E8"));
 puts("PASS: A6/F4A6 CAN 11/29 e legado, fontes preservadas, parcial nao e odometro, zero/uint32, respostas erradas e datas confirmadas por ECU/codigo/sessao sem retroagir ao evento.");
}
