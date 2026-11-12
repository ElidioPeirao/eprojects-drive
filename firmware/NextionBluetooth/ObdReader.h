#pragma once
#include <Arduino.h>
#include <BluetoothSerial.h>
#include <BLEDevice.h>
#include <BLEClient.h>
#include <atomic>
#include "Types.h"
#include "ObdParser.h"
#include "Signals.h"
#include "PollPlan.h"
#include "ElmTiming.h"
#include "BatchFallback.h"
#include "SensorBackoff.h"
#include "AlertPoll.h"
#include "DtcParser.h"
#include "FreezeFrame.h"
#include "Odometer.h"
#include "DiagnosticLog.h"
#include <esp_gattc_api.h>

class ObdReader {
 public:
  ObdReader(BluetoothSerial &classic, BLEClient *&ble, RadioMode &mode);
  void begin(QueueHandle_t events);
  void prepareStart();
  void requestStop();
  void selectPeer(const char*mac){batchFallback.selectPeer(mac);}
  bool takeReconnectRequest(){return reconnectRequested.exchange(false);}
  bool start();
  void stop(const char *reason="Leitura parada");
  void linkDown();
  void tick();
  void identify();
  void diagnose();
  void clearFaults();
  void freezeFrame(const Job &job);
  void odometer(const Job &job);
  void prepareDiagnostics(){diagnosticCancel=false;}
  void cancelDiagnostics(){diagnosticCancel=true;}
  void setRacing(bool enabled){racingMode=enabled;}
  void setSelection(uint32_t mask){selectedMask=mask&ALL_SIGNAL_MASK;}
  void setWatchMask(uint32_t mask){watchMask=mask&ALL_SIGNAL_MASK;}
  bool isRunning() const {return running;}
  uint32_t responseMs() const {return metricRtt.load();}
  uint32_t queryCount() const {return metricQueries.load();}
  uint32_t failures() const {return metricErrors.load();}
  unsigned protocol() const {return metricProtocol.load();}
  static void gattEvent(esp_gattc_cb_event_t,esp_gatt_if_t,esp_ble_gattc_cb_param_t*);
 private:
  BluetoothSerial &serial;
  BLEClient *&client;
  RadioMode &mode;
  QueueHandle_t queue=nullptr, rx=nullptr;
  uint16_t txHandle=0,rxHandle=0,cccdHandle=0;
  bool writeWithResponse=true,rxIndicate=false,discoveryReady=false;
  std::atomic<bool> searchDone{false},notifyDone{false},descriptorDone{false};
  std::atomic<int> searchStatus{-1},notifyStatus{-1},descriptorStatus{-1};
  String lastInfo;
  std::atomic<bool> stopRequested{false}, overflow{false};
  std::atomic<bool> running{false};
  bool synchronized=true,diagnosing=false;
  std::atomic<bool> diagnosticCancel{false};
  bool dtcEvent(EventType,unsigned,uint32_t,const char*,bool valid=false);
  bool freezeEvent(EventType,uint32_t,unsigned,uint32_t,const char*,bool valid=false);
  std::atomic<uint32_t> selectedMask{DEFAULT_SIGNAL_MASK},watchMask{0};
  uint32_t availableMask=0,knownMask=0;
  std::atomic<bool> racingMode{false};unsigned racePoll=0;
  PollPlan pollPlan={};bool batchEnabled=false;
  BatchFallback batchFallback={};std::atomic<bool> reconnectRequested{false};
  uint32_t perfAt=0,perfQueries=0,perfSamples=0,perfRtt=0;
  void performance(unsigned,uint32_t);
  uint32_t lastPoll=0,lastResponseAt=0,lastDataAt=0,firstDataAt=0;
  std::atomic<uint32_t> metricRtt{0},metricQueries{0},metricErrors{0},metricProtocol{0};
  ElmResponsePlan fastPlans[SIGNAL_COUNT+1]={};
  SensorBackoff backoff={};
  bool baroSupported=false,baroValid=false;int32_t baroValue=0;uint32_t baroAt=0,baroAttempt=0;
  bool timedRead(const char *,String &,const unsigned *,unsigned);
  static ObdReader *instance;

  void emit(EventType type,const char *message="",uint32_t number=0);
  void info(const char *message);
  void sample(unsigned index,int32_t value,bool valid);
  void publishCapabilities();
  bool connected();
  bool prepareTransport();
  void drain();
  bool send(const char *cmd);
  bool read(const char *cmd,String &reply,uint32_t timeout);
  bool resync();
  bool waitFlag(std::atomic<bool> &flag,uint32_t timeout,const char *stage);
  bool subscribe();
};
