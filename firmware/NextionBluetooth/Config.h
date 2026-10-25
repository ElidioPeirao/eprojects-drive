#pragma once
// ESP32 DevKit com ESP32-WROOM-32 (Bluetooth classico + BLE).
// Arduino IDE: pacote esp32 by Espressif Systems 3.3.2.
// Placa ESP32 Dev Module / Partition Scheme: Huge APP (3MB No OTA).
constexpr int NEXTION_RX_PIN = 16; // TX do Nextion, nivel TTL 3.3V. Converter nivel se TX for 5V.
constexpr int NEXTION_TX_PIN = 17; // Envia ao RX do Nextion.
constexpr unsigned NEXTION_BAUD = 115200;
constexpr unsigned SCAN_MS = 10000;
constexpr unsigned CONNECT_TIMEOUT_MS = 15000;
constexpr unsigned PAIR_TIMEOUT_MS = 30000;
constexpr int MAX_DEVICES = 24;
constexpr int VISIBLE_ROWS = 4;
constexpr char LOCAL_BT_NAME[] = "EPROJECTS-DRIVE";

// Opcional: UUIDs especificos, se o adaptador nao usar um perfil UART conhecido.
constexpr char OBD_BLE_SERVICE[] = "";
constexpr char OBD_BLE_TX[] = "";
constexpr char OBD_BLE_RX[] = "";
