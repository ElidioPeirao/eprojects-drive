#include <assert.h>
#include <stdio.h>
#include "../firmware/NextionBluetooth/DtcParser.h"
int main(){
 DtcResult r;char code[6];
 dtcFormat(0x0133,code);assert(!strcmp(code,"P0133"));
 dtcFormat(0xd016,code);assert(!strcmp(code,"U1016"));
 for(unsigned v=0;v<65536;++v){
  dtcFormat((uint16_t)v,code);const char *groups="PCBU";unsigned group=strchr(groups,code[0])-groups;
  unsigned raw=(group<<14)|((code[1]-'0')<<12)|(dtcHex(code[2])<<8)|(dtcHex(code[3])<<4)|dtcHex(code[4]);assert(v==raw);
 }
 dtcParse("03\r43 01 33 00 00 00 00\r>",3,0,&r);assert(r.count==1&&r.entries[0].value==0x0133&&dtcState(&r)==DTC_OK);
 dtcParse("43 00 00 00 00 00 00\r",3,0,&r);assert(!r.count&&dtcState(&r)==DTC_OK);
 dtcParse("43\r",3,0,&r);assert(dtcState(&r)==DTC_ERROR);
 dtcParse("47D01600000000\r",7,0,&r);assert(r.count==1&&r.entries[0].value==0xd016);
 dtcParse("7E8 04 43 01 01 33 00 00 00\r",3,3,&r);assert(r.count==1&&r.entries[0].ecu==0x7e8&&r.entries[0].value==0x0133);
 dtcParse("18 DA F1 10 04 4A 01 03 00 00 00 00\r",10,8,&r);assert(r.count==1&&r.entries[0].ecu==0x18daf110&&r.entries[0].value==0x0300);
 dtcParse("7E8 02 43 00 00 00 00 00 00\r",3,3,&r);assert(!r.count&&dtcState(&r)==DTC_OK);
 dtcParse("7E8 04 43 02 01 33 00 00 00\r",3,3,&r);assert(r.count==0&&dtcState(&r)==DTC_ERROR);
 const char *multi="7E8 10 0A 43 04 01 33 03 00\r7E9 10 08 43 03 D0 16 04 20\r7E8 21 04 20 05 00 00 00 00\r7E9 21 05 00 00 00 00 00 00\r";
 dtcParse(multi,3,3,&r);assert(r.count==7&&dtcState(&r)==DTC_OK);
 assert(r.entries[0].ecu==0x7e8&&r.entries[4].ecu==0x7e9);
 dtcParse("7E8 10 08 43 03 01 33 03 00\r7E8 22 04 20 00 00 00 00 00\r",3,3,&r);assert(!r.count&&dtcState(&r)==DTC_ERROR);
 dtcParse("7E8 10 08 43 03 01 33 03 00\r",3,3,&r);assert(!r.count&&dtcState(&r)==DTC_ERROR);
 dtcParse("7E8 04 43 01 01 33 00 00 00\r7E9 10 08 43 03 01 33 03 00\r",3,3,&r);assert(r.count==1&&dtcState(&r)==DTC_PARTIAL);
 dtcParse("7E8 03 7F 0A 11 00 00 00 00\r",10,3,&r);assert(dtcState(&r)==DTC_UNSUPPORTED);
 dtcParse("NO DATA\r>",3,0,&r);assert(dtcState(&r)==DTC_NO_RESPONSE);
 dtcParse("SEARCHING...\rUNABLE TO CONNECT\r>",3,0,&r);assert(dtcState(&r)==DTC_ERROR);
 dtcParse("7E8 06 41 01 81 07 65 04 00\r7E9 06 41 01 02 00 00 00 00\r",1,3,&r);assert(r.milKnown&&r.milOn&&r.reported==3);
 dtcParse("41 01 00 07 65 04\r",1,0,&r);assert(r.milKnown&&!r.milOn&&!r.reported);
 dtcParse("41 01 00 07 65\r",1,0,&r);assert(!r.milKnown&&r.malformed);
 assert(dtcProtocol("ATDPN\rA6\r>")==6);assert(dtcProtocol("A7\r")==7);assert(dtcProtocol("3\r")==3);assert(dtcProtocol("NO DATA\r")==0);
 memset(&r,0,sizeof(r));for(unsigned i=1;i<80;++i)dtcAdd(&r,0x7e8,i);assert(r.count==DTC_LIMIT&&r.truncated);
 puts("OK: 65536 codigos, CAN11/29, ISO-TP intercalado, legado, MIL, falhas e limites.");
 return 0;
}
