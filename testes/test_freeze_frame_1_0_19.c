#include <assert.h>
#include <stdio.h>
#include "../firmware/NextionBluetooth/FreezeFrame.h"
static void decode(const char *s,unsigned headers,unsigned pid,unsigned size,uint32_t ecu,uint32_t expected){FreezeReply p;uint32_t v=0;freezeParse(s,headers,pid,0,size,1,ecu,&p);assert(freezeRaw(&p,&v)&&v==expected);}
int main(void){
 decode("7E8 05 42 0C 00 0D 98 00 00\r>",3,12,2,0x7e8,3480);
 decode("18 DA F1 10 04 42 0D 00 00 00 00 00\r",8,13,1,0x18daf110,0);
 // Independent golden legacy reply from the ECUsim 2000/5100 Programming Manual, section 5.4.
 decode("41 6B 10 42 0C 00 0F A0 E3\r",6,12,2,0x416b10,4000);
 decode("7E8 07 42 00 00 BE 3F A8 13\r",3,0,4,0x7e8,0xbe3fa813UL);
 FreezeReply p;uint32_t owner=0,raw=0;uint16_t other=0;
 freezeParse("7E9 05 42 02 00 01 33 00 00\r7E8 05 42 02 00 03 00 00 00\r",3,2,0,2,1,0x7e8,&p);assert(freezeOwner(&p,0x0300,&owner,&other)==FF_OK&&owner==0x7e8);
 freezeParse("7E8 05 42 02 00 01 33 00 00\r",3,2,0,2,1,0x7e8,&p);assert(freezeOwner(&p,0x0300,&owner,&other)==FF_OTHER_DTC&&other==0x0133);
 freezeParse("7E8 05 42 02 00 00 00 00 00\r",3,2,0,2,1,0x7e8,&p);assert(freezeOwner(&p,0x0300,&owner,&other)==FF_EMPTY);
 freezeParse("486B104202000300AA\r486B114202000300AB\r",6,2,0,2,0,0,&p);assert(freezeOwner(&p,0x0300,&owner,&other)==FF_AMBIGUOUS);
 freezeParse("7E9 03 7F 02 11 00 00 00 00\r7E8 05 42 02 00 03 00 00 00\r",3,2,0,2,1,0x7e8,&p);assert(freezeOwner(&p,0x0300,&owner,&other)==FF_OK);
 freezeParse("7E8 03 7F 02 11 00 00 00 00\r",3,2,0,2,1,0x7e8,&p);assert(freezeOwner(&p,0x0300,&owner,&other)==FF_UNSUPPORTED);
 freezeParse("NO DATA\r>",3,2,0,2,1,0x7e8,&p);assert(freezeOwner(&p,0x0300,&owner,&other)==FF_EMPTY);
 freezeParse("?\r>",3,2,0,2,1,0x7e8,&p);assert(freezeOwner(&p,0x0300,&owner,&other)==FF_UNSUPPORTED);
 const char *wrong[]={"7E8 04 41 0C 0D 98 00 00 00\r","7E8 05 42 0C 01 0D 98 00 00\r","7E9 05 42 0C 00 0D 98 00 00\r","020C00\rSEARCHING...\r>","7E8 05 42 0C 00 0D\r","7E8 04 42 0C 00 0D 00 00 00\r","7E8 10 0A 42 0C 00 0D 98 00\r7E8 21 00 00 00 00 00 00 00\r"};
 for(unsigned i=0;i<sizeof(wrong)/sizeof(*wrong);++i){freezeParse(wrong[i],3,12,0,2,1,0x7e8,&p);assert(!freezeRaw(&p,&raw));}
 freezeParse("7E8 05 42 0C 00 0D 98 00 00\r7E8 05 42 0C 00 0D 99 00 00\r",3,12,0,2,1,0x7e8,&p);assert(!freezeRaw(&p,&raw));
 assert(freezeValue(0,3480)==870);assert(freezeValue(1,0)==0);assert(freezeValue(2,130)==90);assert(freezeValue(5,90)==90);assert(freezeValue(7,100)==300);assert(freezeValue(8,4500)==4500);
 FreezeSnapshot snap;freezeReset(&snap,42,0x0300,0x7e8,0);assert(snap.request==42&&snap.dtc==0x0300&&!snap.valid&&!snap.simulated);snap.valid=3;snap.values[0]=870;freezeReset(&snap,43,0x0133,0x7e9,1);assert(!snap.valid&&!snap.values[0]&&snap.simulated);
 // Truncate every possible byte boundary: no incomplete message is accepted as the full RPM reply.
 const char golden[]="7E8 05 42 0C 00 0D 98";char truncated[64];
 for(unsigned n=0;n<strlen(golden);++n){memcpy(truncated,golden,n);truncated[n]=0;freezeParse(truncated,3,12,0,2,1,0x7e8,&p);assert(!freezeRaw(&p,&raw));}
 puts("PASS: Freeze Frame CAN 11/29 bits, exemplo legado ECUsim, mapa Mode 02, ECU/DTC/frame corretos, ambiguidades, respostas negativas, dados ao vivo recusados, truncamentos, zero e decimais.");
}
