#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../firmware/NextionBluetooth/PanelProfiles.h"
#include "../firmware/NextionBluetooth/TripHistory.h"
#include "../firmware/NextionBluetooth/HmiGesture.h"
#include "../firmware/NextionBluetooth/ElmTiming.h"
#include "../firmware/NextionBluetooth/RacingPoll.h"
static int touch(HmiGesture *g,int x,int y,int down,uint32_t at,int panel){
 unsigned char bytes[]={0x67,x>>8,x&255,y>>8,y&255,down,255,255,255};int direction=0;
 for(unsigned i=0;i<9;++i)assert(gestureByte(g,bytes[i],panel,at,&direction));
 return direction;
}
int main(void){
 ProfileStore p;profilesInit(&p);
 assert(profileSave(&p,0,"  meu painel  ",3));assert(!strcmp(p.slots[0].name,"MEU PAINEL"));
 assert(!profileSave(&p,1,"meu painel",7));assert(!profileSave(&p,1,"",3));assert(!profileSave(&p,1,"@UPDATE:START",3));
 assert(!profileSave(&p,1,"ABCDEFGHIJKLMNOPQ",3));assert(!profileSave(&p,1,"OK",ALL_SIGNAL_MASK));
 assert(profileSave(&p,1,"MODO TURBO 2",0xfff));assert(signalCount(panelMask(ALL_SIGNAL_MASK))==12);
 profilesSeal(&p);assert(profilesValid(&p));p.slots[0].mask^=4;assert(!profilesValid(&p));p.slots[0].mask^=4;
 TripHistory t;tripInit(&t);tripSpeed(&t,1,36,1000);tripSpeed(&t,1,36,2000);
 assert(t.active&&t.current.observedMs==1000&&t.current.distanceMm==10000);
 tripSpeed(&t,1,200,1900);tripSpeed(&t,1,200,2000);assert(t.lastAt==2000&&t.current.distanceMm==10000&&t.current.maxSpeed==36);
 tripSensor(&t,0,5000,1);tripSensor(&t,2,92,1);tripSensor(&t,2,85,1);
 assert(t.current.maxRpm==5000&&t.current.maxCoolant==92);
 tripSpeed(&t,1,36,6000);assert(t.current.distanceMm==10000&&t.current.maxGapMs==4000);
 tripSpeed(&t,0,255,6100);tripSpeed(&t,1,36,7000);assert(t.current.distanceMm==10000);
 tripSpeed(&t,1,36,8000);assert(t.current.distanceMm==20000);
 tripSeal(&t);TripStore store=t.store;TripHistory restored;
 assert(tripLoad(&restored,&store)&&restored.store.count==1&&restored.store.rows[0].interrupted);
 assert(!restored.active&&restored.store.rows[0].distanceMm==20000);
 store.checksum^=1;assert(!tripLoad(&restored,&store));store.checksum^=1;
 tripFinish(&t,0);assert(t.store.count==1&&!t.active&&t.hold);
 tripSpeed(&t,1,100,9000);assert(!t.active);tripStart(&t);tripSpeed(&t,1,100,10000);tripSpeed(&t,1,100,11000);tripFinish(&t,0);
 assert(t.store.count==2&&t.store.rows[0].id>t.store.rows[1].id);
 for(unsigned i=0;i<25;++i){tripStart(&t);tripSpeed(&t,1,0,20000+i*1000);tripFinish(&t,0);}
 assert(t.store.count==TRIP_MAX);
 tripInit(&t);tripSpeed(&t,1,36,0xffffff00);tripSpeed(&t,1,36,744);
 assert(t.current.observedMs==1000&&t.current.distanceMm==10000);
 HmiGesture g={0};
 assert(!touch(&g,400,150,1,1000,1));assert(touch(&g,100,160,0,1250,1)==1);
 assert(!touch(&g,100,150,1,1600,1));assert(touch(&g,400,160,0,1800,1)==-1);
 assert(!touch(&g,200,150,1,2100,1));assert(!touch(&g,205,150,0,2300,1));
 assert(!touch(&g,400,280,1,2600,1));assert(!touch(&g,100,285,0,2800,1));
 assert(!touch(&g,400,150,1,3100,0));assert(!touch(&g,100,155,0,3300,0));
 assert(!touch(&g,400,150,1,3600,1));assert(!touch(&g,100,250,0,3800,1));
 assert(!touch(&g,400,150,1,4000,1));gestureDrag(&g,100,150,4150);assert(touch(&g,0,0,0,4200,1)==1);
 assert(!touch(&g,100,150,1,4600,1));gestureDrag(&g,400,150,4750);assert(touch(&g,100,150,0,4800,1)==-1);
 unsigned ids[6]={1,0};ElmResponsePlan ep={0};
 assert(elmCompleteResponses("410D440C1AF8\r>",ids,2)==1);
 assert(elmCompleteResponses("410D440C1AF8\r410D440C1AF8\r>",ids,2)==2);
 assert(!elmCompleteResponses("010D0C\r410D440C1AF8\r>",ids,2));
 assert(!elmCompleteResponses("NO DATA\r>",ids,2));
 assert(!elmCompleteResponses("410D44\r>",ids,2));
 for(unsigned i=0;i<2;++i){elmObserve(&ep,2);assert(!elmExpected(&ep));}
 elmObserve(&ep,2);assert(elmExpected(&ep)==2);ep.disabled=1;assert(!elmExpected(&ep));
 unsigned speed=0;
 for(unsigned i=0;i<1000;++i){unsigned n=racingChoose(ALL_SIGNAL_MASK,i,1,ids);assert(n&&n<=2);if(ids[0]==1)++speed;}
 assert(speed>=980);
 int32_t value;char out[32];assert(signalDecode("410B96",7,&value)&&value==150);
 signalFormat(7,value,out,sizeof(out));assert(!strcmp(out,"1.50"));
 assert(signalDecode("410A64",13,&value)&&value==300);signalFormat(13,value,out,sizeof(out));assert(!strcmp(out,"3.00"));
 signalFormat(15,-60,out,sizeof(out));assert(!strcmp(out,"-0.60"));assert(!signalDecode("410B96",15,&value));
 printf("PASS 1.0.10: perfis, nomes, CRC, limite 12; viagens, lacunas, corte de energia, rollover, 20 registros; swipes; respostas ELM; prioridade Racing; bar e MAF.\n");
 return 0;
}
