#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
// Enquadramento apenas do inicio do TFT; binario iniciado passa sem alteracao.
struct NxUploadGate {
 bool ready=false,started=false;unsigned early=0,skipped=0,used=0;
 uint8_t header[64]={0};
 size_t filter(uint8_t *data,size_t n){
  if(!ready){early+=n;return 0;}
  size_t out=0;
  for(size_t i=0;i<n;++i){
   // Alguns emissores repetem FF do terminador antes do primeiro byte do TFT.
   if(!started&&data[i]==255){++skipped;continue;}
   started=true;
   if(used<sizeof(header))header[used++]=data[i];
   data[out++]=data[i];
  }
  return out;
 }
 bool valid(uint32_t size)const{
  const uint8_t magic[]={0,1,'D','N','x','E'};
  uint32_t length=(uint32_t)header[60]|((uint32_t)header[61]<<8)|((uint32_t)header[62]<<16)|((uint32_t)header[63]<<24);
  return used==sizeof(header)&&memcmp(header,magic,sizeof(magic))==0&&length==size;
 }
};
