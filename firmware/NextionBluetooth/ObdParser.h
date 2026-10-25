#pragma once
#include <stdint.h>
#include <stddef.h>
#include <ctype.h>
#include <string.h>
/* Parser portavel, tambem executado em testes nativos no computador.
   Aceita ATH0, cabecalhos CAN 11/29 bits, eco e respostas de varias ECUs.
   Nunca procura um PID misturando bytes de linhas diferentes. */
static int obdHex(char c) {
  c=(char)toupper((unsigned char)c);
  return c>='0'&&c<='9' ? c-'0' : c>='A'&&c<='F' ? c-'A'+10 : -1;
}
static int obdParsePid(const char *reply, uint8_t pid, unsigned bytes, uint32_t *value) {
  const char *p=reply;
  while(*p) {
    char line[160];size_t n=0;int valid=1;
    while(*p=='\r'||*p=='\n'||*p=='>')++p;
    if(p[0]>='0'&&p[0]<='9'&&p[1]==':')p+=2;
    while(*p && *p!='\r' && *p!='\n' && *p!='>') {
      unsigned char c=(unsigned char)*p++;
      if(isspace(c))continue;
      if(!isxdigit(c))valid=0;
      if(n<sizeof(line)-1)line[n++]=(char)toupper(c);else valid=0;
    }
    line[n]=0;
    if(valid && bytes>0 && bytes<=4) {
      const unsigned offsets[]={0,2,5,10};
      for(unsigned k=0;k<4;++k) {
        unsigned i=offsets[k];
        if(n<i+4+bytes*2)continue;
        if(line[i]!='4'||line[i+1]!='1'||obdHex(line[i+2])!=(pid>>4)||obdHex(line[i+3])!=(pid&15))continue;
        uint32_t result=0;
        for(unsigned b=0;b<bytes*2;++b)result=(result<<4)|(unsigned)obdHex(line[i+4+b]);
        *value=result;return 1;
      }
    }
    if(*p)++p;
  }
  return 0;
}
static int obdDecodeRpm(const char *reply, int *rpm) {
  uint32_t value=0;if(!obdParsePid(reply,0x0C,2,&value))return 0;
  *rpm=(int)(value/4);return 1;
}
static int obdDecodeSpeed(const char *reply, int *speed) {
  uint32_t value=0;if(!obdParsePid(reply,0x0D,1,&value))return 0;
  *speed=(int)value;return 1;
}
