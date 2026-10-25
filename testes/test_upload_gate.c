#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdbool.h>
#include <stdio.h>
#include <assert.h>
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
 bool valid(uint32_t size){
  const uint8_t magic[]={0,1,'D','N','x','E'};
  uint32_t length=(uint32_t)header[60]|((uint32_t)header[61]<<8)|((uint32_t)header[62]<<16)|((uint32_t)header[63]<<24);
  return used==sizeof(header)&&memcmp(header,magic,sizeof(magic))==0&&length==size;
 }

int main(){
 uint8_t data[4096+8];memset(data,255,sizeof(data));
 assert(filter(data,3)==0&&early==3);
 ready=true;
 FILE *f=fopen("D:/EPROJECTS_Bluetooth_ESP32/EPROJECTS_Bluetooth_OBD_Diagnostico_V8/ihm/EPROJECTS_OBD_DIAGNOSTICO_V8.tft","rb");assert(f);
 unsigned inHash=2166136261U,outHash=2166136261U,total=0,output=0;
 assert(filter(data,6)==0&&skipped==6);
 size_t n;while((n=fread(data,1,4096,f))>0){
  for(size_t i=0;i<n;++i){inHash^=data[i];inHash*=16777619U;}total+=n;
  size_t count=filter(data,n);
  for(size_t i=0;i<count;++i){outHash^=data[i];outHash*=16777619U;}output+=count;
 }
 fclose(f);assert(total>64&&output==total&&inHash==outHash);
 assert(valid(total));assert(!valid(total+1));
 header[0]^=1;assert(!valid(total));
 puts("OK: ACK inicial, prefixo FF, cabecalho e TFT completo preservado byte a byte.");
 return 0;
}
