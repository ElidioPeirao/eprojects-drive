#pragma once
#include <SD.h>
#include <SPI.h>
#include <Preferences.h>
#include <esp_ota_ops.h>
#include <esp_image_format.h>
#include <mbedtls/sha256.h>
#include "MaintenancePolicy.h"
#include "SdClockPolicy.h"
namespace MaintenanceInstall {
inline void command(HardwareSerial&d,const String&s){d.print(s);d.write(255);d.write(255);d.write(255);}
inline bool hashFile(const char*path,uint32_t size,const String&expected){File f=SD.open(path);if(!f||f.size()!=size)return false;mbedtls_sha256_context c;mbedtls_sha256_init(&c);mbedtls_sha256_starts(&c,0);uint8_t b[2048],hash[32];uint32_t at=0;while(at<size){size_t n=f.read(b,min((uint32_t)sizeof(b),size-at));if(!n||(!at&&(n<24||b[0]!=0xe9||!b[1]||b[1]>16||b[12]!=0||b[13]!=0))){mbedtls_sha256_free(&c);return false;}mbedtls_sha256_update(&c,b,n);at+=n;delay(1);}mbedtls_sha256_finish(&c,hash);mbedtls_sha256_free(&c);char hex[65];for(int i=0;i<32;i++)sprintf(hex+2*i,"%02x",hash[i]);hex[64]=0;return expected==hex;}
inline bool hashPartition(const esp_partition_t*p,uint32_t size,const String&expected){if(!p||size>p->size)return false;mbedtls_sha256_context c;mbedtls_sha256_init(&c);mbedtls_sha256_starts(&c,0);uint8_t b[2048],hash[32];for(uint32_t at=0;at<size;){size_t n=min((uint32_t)sizeof(b),size-at);if(esp_partition_read(p,at,b,n)!=ESP_OK){mbedtls_sha256_free(&c);return false;}mbedtls_sha256_update(&c,b,n);at+=n;delay(1);}mbedtls_sha256_finish(&c,hash);mbedtls_sha256_free(&c);char hex[65];for(int i=0;i<32;i++)sprintf(hex+2*i,"%02x",hash[i]);hex[64]=0;return expected==hex;}
inline bool imageValid(const esp_partition_t*p){if(!p)return false;esp_partition_pos_t pos={p->address,p->size};esp_image_metadata_t data={};return esp_image_verify(ESP_IMAGE_VERIFY,&pos,&data)==ESP_OK;}
inline void notice(HardwareSerial&d,const char*message){command(d,"page wifiProgresso");command(d,"tsw 255,0");command(d,String("tMsg.txt=\"")+message+"\"");command(d,"tPct.txt=\"\"");command(d,"tEta.txt=\"Mantenha o aparelho ligado\"");}
inline bool attempt(HardwareSerial&d,Preferences&meta){
 const auto*running=esp_ota_get_running_partition();const auto*target=esp_partition_find_first(ESP_PARTITION_TYPE_APP,ESP_PARTITION_SUBTYPE_APP_FACTORY,"rescue");
 if(!running||running->address!=MaintenancePolicy::MainAddress||!target||target->address!=MaintenancePolicy::Address||target->size!=MaintenancePolicy::Capacity)return false;
 uint32_t size=meta.getUInt("mSize",0);String hash=meta.getString("mHash","");if(!meta.getBool("mReady",false)||!MaintenancePolicy::sizeOk(size)||hash.length()!=64)return false;
 // Keep this verified main application selected throughout the factory erase/write.
 if(esp_ota_set_boot_partition(running)!=ESP_OK)return false;
 const auto*boot=esp_ota_get_boot_partition();if(!boot||boot->address!=running->address)return false;
 // A reset after readback verification only needs the final boot selection.
 bool done=hashPartition(target,size,hash)&&imageValid(target);
 if(!done){
  SPI.begin(18,19,23,27);if(!SD.begin(27,SPI,SdClockPolicy::validated(meta.getUInt("sdClock",SdClockPolicy::Default))))return false;
  bool fileValid=hashFile("/drive-update/maintenance.bin",size,hash);
  if(!MaintenancePolicy::canErase(meta.getUChar("phase",0),meta.getBool("mReady",false),running->address==MaintenancePolicy::MainAddress,boot->address==running->address,fileValid))return false;
  notice(d,"Finalizando atualizacao do sistema...");
  uint32_t erased=(size+4095U)&~4095U;if(esp_partition_erase_range(target,0,erased)!=ESP_OK)return false;
  File f=SD.open("/drive-update/maintenance.bin");uint8_t b[2048];for(uint32_t at=0;at<size;){size_t n=f.read(b,min((uint32_t)sizeof(b),size-at));if(!n||esp_partition_write(target,at,b,n)!=ESP_OK)return false;at+=n;command(d,"tPct.txt=\""+String((uint64_t)at*100/size)+"%\"");delay(1);}f.close();
  if(!hashPartition(target,size,hash)||!imageValid(target))return false;
 }
 if(meta.putUChar("phase",MaintenancePolicy::Written)!=1||esp_ota_set_boot_partition(target)!=ESP_OK)return false;
 Serial.println("MAINT: imagem verificada; iniciando atualizador novo.");Serial.flush();delay(100);ESP.restart();return true;
}
inline void resume(HardwareSerial&display){
 // This marker is also checked in downloaded main images before handoff.
 Serial.println("DRIVE-MAINTENANCE-INSTALLER-V1");
 Preferences meta;if(!meta.begin("drive-ota",false))return;
 if(!MaintenancePolicy::pending(meta.getUChar("phase",0))){meta.end();return;}
 for(;;){if(attempt(display,meta))return;Serial.println("MAINT: aguardando arquivo valido; painel preservado.");notice(display,"Instalacao pendente. Confira o cartao. Tentando novamente...");delay(5000);}
}
}
