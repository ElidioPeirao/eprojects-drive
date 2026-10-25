#pragma once
#include <stdint.h>
typedef struct {uint8_t bytes[5];unsigned used,total;} HmiControl;
// Somente fora de @...: página física (66) e reinício do display (88).
static int hmiControlByte(HmiControl *p,uint8_t c,int *page){
 *page=-1;
 if(!p->used){if(c!=0x66&&c!=0x88)return 0;p->bytes[0]=c;p->used=1;p->total=c==0x66?5:4;return 1;}
 p->bytes[p->used++]=c;if(p->used<p->total)return 1;p->used=0;
 unsigned first=p->bytes[0]==0x66?2:1;
 for(unsigned i=first;i<p->total;++i)if(p->bytes[i]!=255)return 1;
 *page=p->bytes[0]==0x88?-2:p->bytes[1];return 2;
}
