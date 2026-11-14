#pragma once
#include <esp_ota_ops.h>
// Maintenance replacement runs from the main application only, after panel/UI verification.
// Its own Wi-Fi/TLS allocations cannot compete with the Bluetooth controller.
inline bool enterSdUpdater(HardwareSerial&h) {
 const esp_partition_t *recovery=esp_partition_find_first(ESP_PARTITION_TYPE_APP,ESP_PARTITION_SUBTYPE_APP_FACTORY,"rescue");
 if(!recovery||recovery->address!=0x10000||recovery->size!=0x140000)return false;
 if(esp_ota_set_boot_partition(recovery)!=ESP_OK)return false;
 h.flush(true);Serial.flush();delay(100);ESP.restart();return true;
}
