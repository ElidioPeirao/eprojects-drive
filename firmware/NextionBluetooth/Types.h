#pragma once
#include <Arduino.h>
enum RadioMode : uint8_t { CLASSIC = 0, LOW_ENERGY = 1 };
enum JobType : uint8_t { SCAN, CONNECT, DISCONNECT, TEST_OBD, START_OBD, STOP_OBD, READ_DTC, CLEAR_DTC, READ_FREEZE, READ_KILOMETERS };
enum EventType : uint8_t { FOUND, EV_STATUS, LINK_UP, LINK_DOWN, PAIR_REQUEST, PASSKEY_DISPLAY, SCAN_END, OBD_INFO, OBD_RAW, OBD_RPM, OBD_SPEED, OBD_VALUE, OBD_CAPS, DTC_BEGIN, DTC_PROGRESS, DTC_MIL, DTC_ROW, DTC_RESULT, DTC_FINISH, DTC_CLEAR_FINISH, CONNECT_FAILED, FF_BEGIN, FF_VALUE, FF_FINISH, FF_MILEAGE, KM_BEGIN, KM_VALUE, KM_FINISH };
struct Device { char name[48]; char mac[18]; int16_t rssi; uint8_t addrType; };
struct Job { JobType type; Device device; bool automatic; uint32_t request,ecu;uint16_t dtc;bool ecuKnown; };
struct Event { EventType type; Device device; char text[96]; uint32_t number; uint32_t detail; uint32_t at; bool valid; };
