#pragma once
#include <esp_ota_ops.h>
#include <Preferences.h>
// Maintenance replacement runs from the main application only, after panel/UI verification.
// Its own Wi-Fi/TLS allocations cannot compete with the Bluetooth controller.
inline bool enterSdUpdater(HardwareSerial&h) {
 const esp_partition_t *recovery=esp_partition_find_first(ESP_PARTITION_TYPE_APP,ESP_PARTITION_SUBTYPE_APP_FACTORY,"rescue");
 if(!recovery||recovery->address!=0x10000||recovery->size!=0x140000)return false;
 Preferences meta;if(!meta.begin("drive-ota",false))return false;
 bool saved=meta.putBool("fastEntry",true)==1;meta.end();if(!saved)return false;
 if(esp_ota_set_boot_partition(recovery)!=ESP_OK)return false;
 h.print("page wifiProgresso");h.write(255);h.write(255);h.write(255);
 for(const char*line:{"tsw 255,0","sendxy=0","tMsg.txt=\"Abrindo atualizacoes...\"","tPct.txt=\"...\"","tEta.txt=\"Aguarde um instante\""}){h.print(line);h.write(255);h.write(255);h.write(255);}
 h.flush(true);Serial.flush();ESP.restart();return true;
}
