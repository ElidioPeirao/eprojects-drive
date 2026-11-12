#include "ObdReader.h"
#include "RacingPoll.h"
#include "Config.h"
#include "PcTelemetry.h"

ObdReader *ObdReader::instance=nullptr;
ObdReader::ObdReader(BluetoothSerial &s,BLEClient *&b,RadioMode &m):serial(s),client(b),mode(m){}
void ObdReader::begin(QueueHandle_t q) {
  queue=q;if(mode==LOW_ENERGY)rx=xQueueCreate(4096,sizeof(uint8_t));instance=this;
}
void ObdReader::emit(EventType type,const char *message,uint32_t number) {
  Event e={};e.type=type;e.number=number;snprintf(e.text,sizeof(e.text),"%s",message);
  if(queue)xQueueSend(queue,&e,pdMS_TO_TICKS(100));
}
void ObdReader::info(const char *s) {
 emit(OBD_INFO,s,running?1:0);
 if(lastInfo!=s){diagnosticLog.write("OBD",s);if(!PcLink::active.load())Serial.println(s);lastInfo=s;}
}
void ObdReader::prepareStart(){reconnectRequested=false;stopRequested=false;}
void ObdReader::requestStop(){stopRequested=true;reconnectRequested=false;}
bool ObdReader::connected(){return mode==CLASSIC ? serial.connected(0) : client && client->isConnected();}
void ObdReader::gattEvent(esp_gattc_cb_event_t event,esp_gatt_if_t iface,esp_ble_gattc_cb_param_t *p) {
 auto *o=instance;
 if(!o||!o->client||iface!=o->client->getGattcIf())return;
 if(event==ESP_GATTC_SEARCH_CMPL_EVT&&p->search_cmpl.conn_id==o->client->getConnId()){
  o->searchStatus=p->search_cmpl.status;diagnosticLog.format("GATT","Descoberta terminou status=%u",p->search_cmpl.status);o->searchDone=true;
 }else if(event==ESP_GATTC_REG_FOR_NOTIFY_EVT&&p->reg_for_notify.handle==o->rxHandle){
  o->notifyStatus=p->reg_for_notify.status;diagnosticLog.format("GATT","Registro RX status=%u",p->reg_for_notify.status);o->notifyDone=true;
 }else if(event==ESP_GATTC_WRITE_DESCR_EVT&&p->write.conn_id==o->client->getConnId()&&p->write.handle==o->cccdHandle){
  o->descriptorStatus=p->write.status;diagnosticLog.format("GATT","CCCD status=%u",p->write.status);o->descriptorDone=true;
 }else if(event==ESP_GATTC_NOTIFY_EVT&&p->notify.conn_id==o->client->getConnId()&&p->notify.handle==o->rxHandle){
  for(unsigned i=0;i<p->notify.value_len;++i)if(xQueueSend(o->rx,&p->notify.value[i],0)!=pdTRUE)o->overflow=true;
 }
}
bool ObdReader::waitFlag(std::atomic<bool> &flag,uint32_t timeout,const char *stage){
 uint32_t start=millis(),last=0;
 while(!flag.load()&&!stopRequested&&connected()){
  if(millis()-start>=timeout){diagnosticLog.format("ERRO","Timeout %s (%lus)",stage,(unsigned long)(timeout/1000));return false;}
  if(millis()-last>=2000){diagnosticLog.format("BLE","%s: %lus",stage,(unsigned long)((millis()-start)/1000));last=millis();}
  vTaskDelay(pdMS_TO_TICKS(10));
 }
 return flag.load()&&!stopRequested&&connected();
}
void ObdReader::drain() {
  if(mode==CLASSIC){while(serial.available())serial.read();}
  else if(rx){uint8_t c;while(xQueueReceive(rx,&c,0)==pdTRUE){}}
  overflow=false;
}
bool ObdReader::subscribe(){
 notifyDone=false;descriptorDone=false;notifyStatus=-1;descriptorStatus=-1;
 auto peer=client->getPeerAddress();
 diagnosticLog.format("BLE","Assinando RX handle=%u",rxHandle);
 esp_err_t rc=esp_ble_gattc_register_for_notify(client->getGattcIf(),peer.getNative(),rxHandle);
 if(rc!=ESP_OK){diagnosticLog.format("ERRO","Registro notify rc=%d",(int)rc);return false;}
 if(!waitFlag(notifyDone,5000,"registro RX")||notifyStatus!=ESP_GATT_OK)return false;
 esp_gattc_descr_elem_t desc={};uint16_t count=1;
 esp_bt_uuid_t uuid={};uuid.len=ESP_UUID_LEN_16;uuid.uuid.uuid16=0x2902;
 auto status=esp_ble_gattc_get_descr_by_char_handle(client->getGattcIf(),client->getConnId(),rxHandle,uuid,&desc,&count);
 if(status!=ESP_GATT_OK||count==0){diagnosticLog.write("ERRO","Canal RX sem descritor CCCD 2902.");return false;}
 cccdHandle=desc.handle;
 uint16_t serviceCount=0; // propriedade escolhida no prepareTransport
 uint8_t value[2]={(uint8_t)(rxIndicate?2:1),0};
 rc=esp_ble_gattc_write_char_descr(client->getGattcIf(),client->getConnId(),cccdHandle,2,value,ESP_GATT_WRITE_TYPE_RSP,ESP_GATT_AUTH_REQ_NONE);
 if(rc!=ESP_OK){diagnosticLog.format("ERRO","Escrita CCCD rc=%d",(int)rc);return false;}
 if(!waitFlag(descriptorDone,5000,"assinatura CCCD")||descriptorStatus!=ESP_GATT_OK)return false;
 vTaskDelay(pdMS_TO_TICKS(150));drain();synchronized=true;
 diagnosticLog.format("BLE","UART pronta TX=%u RX=%u",txHandle,rxHandle);
 return true;
}
bool ObdReader::prepareTransport() {
 if(!connected()){info("Conecte o USCAN na tela Bluetooth primeiro.");return false;}
 if(mode==CLASSIC){synchronized=true;return true;}
 if(!rx){info("Sem memoria para receber dados BLE.");return false;}
 if(txHandle&&rxHandle)return true;
 info("Descobrindo servicos BLE (prazo 15 segundos)...");
 if(!discoveryReady){
 searchDone=false;searchStatus=-1;
 // Busca assincrona: nao chama BLEClient::getServices(), que espera sem prazo.
 auto rc=esp_ble_gattc_search_service(client->getGattcIf(),client->getConnId(),nullptr);
 if(rc!=ESP_OK)diagnosticLog.format("ERRO","Busca servicos rc=%d",(int)rc);
 if(rc!=ESP_OK||!waitFlag(searchDone,15000,"descoberta GATT")||searchStatus!=ESP_GATT_OK){
  info(stopRequested?"Descoberta BLE cancelada.":"BLE nao respondeu a descoberta. Reconecte.");
  return false;
 }
 discoveryReady=true;
 }
 struct Candidate {uint16_t tx,rx;bool rsp,ind;int score;};
 Candidate best={};int generic=0;
 const char *profiles[][3]={
  {"0000ffe0-0000-1000-8000-00805f9b34fb","0000ffe1-0000-1000-8000-00805f9b34fb","0000ffe1-0000-1000-8000-00805f9b34fb"},
  {"0000ffe0-0000-1000-8000-00805f9b34fb","0000ffe2-0000-1000-8000-00805f9b34fb","0000ffe1-0000-1000-8000-00805f9b34fb"},
  {"0000fff0-0000-1000-8000-00805f9b34fb","0000fff2-0000-1000-8000-00805f9b34fb","0000fff1-0000-1000-8000-00805f9b34fb"},
  {"0000fff0-0000-1000-8000-00805f9b34fb","0000fff1-0000-1000-8000-00805f9b34fb","0000fff1-0000-1000-8000-00805f9b34fb"},
  {"6e400001-b5a3-f393-e0a9-e50e24dcca9e","6e400002-b5a3-f393-e0a9-e50e24dcca9e","6e400003-b5a3-f393-e0a9-e50e24dcca9e"},
  {"49535343-fe7d-4ae5-8fa9-9fafd205e455","49535343-8841-43f4-a8d4-ecbe34729bb3","49535343-1e4d-4bd9-ba61-23c647249616"},
  {OBD_BLE_SERVICE,OBD_BLE_TX,OBD_BLE_RX}
 };
 for(uint16_t si=0;si<32&&!stopRequested;++si){
  esp_gattc_service_elem_t service={};uint16_t n=1;
  if(esp_ble_gattc_get_service(client->getGattcIf(),client->getConnId(),nullptr,&service,&n,si)!=ESP_GATT_OK||!n)break;
  BLEUUID su(service.uuid);diagnosticLog.format("SVC","%s",su.toString().c_str());
  esp_gattc_char_elem_t chars[32]={};uint16_t count=32;
  if(esp_ble_gattc_get_all_char(client->getGattcIf(),client->getConnId(),service.start_handle,service.end_handle,chars,&count,0)!=ESP_GATT_OK)continue;
  for(unsigned i=0;i<count;++i){
   BLEUUID cu(chars[i].uuid);auto prop=chars[i].properties;
   diagnosticLog.format("UUID","%s",cu.toString().c_str());
   diagnosticLog.format("PROP","handle=%u write=%d notify=%d ind=%d",chars[i].char_handle,!!(prop&(ESP_GATT_CHAR_PROP_BIT_WRITE|ESP_GATT_CHAR_PROP_BIT_WRITE_NR)),!!(prop&ESP_GATT_CHAR_PROP_BIT_NOTIFY),!!(prop&ESP_GATT_CHAR_PROP_BIT_INDICATE));
  }
  for(unsigned pi=0;pi<sizeof(profiles)/sizeof(profiles[0]);++pi){
   auto &p=profiles[pi];if(!p[0][0]||!su.equals(BLEUUID(p[0])))continue;
   for(unsigned wi=0;wi<count;++wi)for(unsigned ri=0;ri<count;++ri){
    auto w=chars[wi].properties,q=chars[ri].properties;
    if(!(w&(ESP_GATT_CHAR_PROP_BIT_WRITE|ESP_GATT_CHAR_PROP_BIT_WRITE_NR))||!(q&(ESP_GATT_CHAR_PROP_BIT_NOTIFY|ESP_GATT_CHAR_PROP_BIT_INDICATE)))continue;
    if(!BLEUUID(chars[wi].uuid).equals(BLEUUID(p[1]))||!BLEUUID(chars[ri].uuid).equals(BLEUUID(p[2])))continue;
    int score=(pi==6)?100:60-(int)pi;
    if(score>best.score)best={chars[wi].char_handle,chars[ri].char_handle,!!(w&ESP_GATT_CHAR_PROP_BIT_WRITE),!(q&ESP_GATT_CHAR_PROP_BIT_NOTIFY),score};
   }
  }
  // Inferencia so em servico de fabricante com um unico par elegivel.
  if(service.uuid.len!=ESP_UUID_LEN_16||service.uuid.uuid.uuid16>=0xff00){
   for(unsigned wi=0;wi<count;++wi)for(unsigned ri=0;ri<count;++ri){
    auto w=chars[wi].properties,q=chars[ri].properties;
    if((w&(ESP_GATT_CHAR_PROP_BIT_WRITE|ESP_GATT_CHAR_PROP_BIT_WRITE_NR))&&(q&(ESP_GATT_CHAR_PROP_BIT_NOTIFY|ESP_GATT_CHAR_PROP_BIT_INDICATE))){
     ++generic;if(best.score==0)best={chars[wi].char_handle,chars[ri].char_handle,!!(w&ESP_GATT_CHAR_PROP_BIT_WRITE),!(q&ESP_GATT_CHAR_PROP_BIT_NOTIFY),1};
    }
   }
  }
 }
 if(stopRequested){info("Descoberta BLE cancelada.");return false;}
 if(!best.score||(best.score==1&&generic!=1)){
  info("Canal BLE ambiguo. Confira UUIDs em MONITOR.");return false;
 }
 txHandle=best.tx;rxHandle=best.rx;writeWithResponse=best.rsp;rxIndicate=best.ind;
 if(!subscribe()){txHandle=rxHandle=0;info("Falhou assinatura BLE. Confira MONITOR.");return false;}
 return true;
}
bool ObdReader::send(const char *cmd) {
  String line=String(cmd)+"\r";if(!PcLink::active.load())Serial.printf("OBD TX: %s\n",cmd);diagnosticLog.write("TX",cmd);
  if(mode==CLASSIC)return serial.write((const uint8_t*)line.c_str(),line.length())==line.length();
  if(!txHandle || !connected())return false;
  auto rc=esp_ble_gattc_write_char(client->getGattcIf(),client->getConnId(),txHandle,line.length(),(uint8_t*)line.c_str(),
    writeWithResponse?ESP_GATT_WRITE_TYPE_RSP:ESP_GATT_WRITE_TYPE_NO_RSP,ESP_GATT_AUTH_REQ_NONE);
  if(rc!=ESP_OK)diagnosticLog.format("ERRO","write GATT=%d",(int)rc);
  return rc==ESP_OK;
}
bool ObdReader::resync() {
  // Apos timeout nao atribui uma resposta atrasada ao proximo PID.
  // Primeiro espera o prompt da transacao anterior, sem enviar nova consulta.
  uint32_t start=millis();
  while(millis()-start<1500 && !stopRequested && connected()) {
    int c=-1;
    if(mode==CLASSIC){if(serial.available())c=serial.read();}
    else {uint8_t byte;if(xQueueReceive(rx,&byte,0)==pdTRUE)c=byte;}
    if(c=='>'){synchronized=true;drain();return true;}
    vTaskDelay(pdMS_TO_TICKS(5));
  }
  return false;
}
bool ObdReader::read(const char *cmd,String &reply,uint32_t timeout) {
  lastResponseAt=lastDataAt=firstDataAt=0;String dataLine;reply="";if(stopRequested || !connected())return false;
  if(!synchronized && !resync())return false;
  drain();if(!send(cmd))return false;
  synchronized=false;uint32_t start=millis();
  while(millis()-start<timeout && !stopRequested && !(diagnosing&&diagnosticCancel) && connected()) {
    int c=-1;
    if(mode==CLASSIC){if(serial.available())c=serial.read();}
    else {uint8_t byte;if(xQueueReceive(rx,&byte,0)==pdTRUE)c=byte;}
    if(c=='>') {
      lastResponseAt=millis();synchronized=true;
      if(!PcLink::active.load())Serial.printf("OBD RX: %s\n",reply.c_str());
      diagnosticLog.write("RX",reply.c_str());
      emit(OBD_RAW,reply.c_str());
      return !overflow.load();
    }
    if(c>=0) {
      if(c>32&&c!='>')lastDataAt=millis();
      if(c=='\r'||c=='\n')dataLine="";
      else if(c!=' '&&dataLine.length()<64)dataLine+=char(c);
      if(!firstDataAt&&cmd[0]=='0'&&cmd[1]=='1'&&dataLine.length()>=6&&dataLine[0]=='4'&&dataLine[1]=='1'&&dataLine[2]==cmd[2]&&dataLine[3]==cmd[3])firstDataAt=millis();
      if(reply.length()<(diagnosing?4094U:510U))reply+=char(c);else overflow=true;
    } else vTaskDelay(pdMS_TO_TICKS(1));
  }
  if(!PcLink::active.load())Serial.printf("OBD timeout/cancelado: %s\n",reply.c_str());
  diagnosticLog.write("ERRO",reply.length()?reply.c_str():"Sem resposta / timeout");
  emit(OBD_RAW,reply.length()?reply.c_str():"Sem resposta / timeout");return false;
}
void ObdReader::sample(unsigned index,int32_t value,bool valid){
 if(index==28){baroValid=valid;if(valid){baroValue=value;baroAt=millis();}}
 Event e={};e.type=OBD_VALUE;e.detail=index;e.number=(uint32_t)value;e.valid=valid;e.at=firstDataAt?firstDataAt:lastDataAt?lastDataAt:lastResponseAt?lastResponseAt:millis();
 if(queue)xQueueSend(queue,&e,pdMS_TO_TICKS(10));
 if(index==7){bool good=valid&&baroValid&&millis()-baroAt<60000;sample(15,good?value-baroValue:0,good);}
}
bool ObdReader::timedRead(const char *cmd,String &reply,const unsigned *ids,unsigned count){
 int slot=count==1?(int)ids[0]:count==2&&ids[0]==1&&ids[1]==0?SIGNAL_COUNT:-1;
 unsigned expected=slot>=0&&metricProtocol.load()>=6&&metricProtocol.load()<=9?elmExpected(&fastPlans[slot]):0;
 char request[24];snprintf(request,sizeof(request),"%s",cmd);
 if(expected)snprintf(request,sizeof(request),"%s%X",cmd,expected);
 uint32_t began=millis();bool ok=read(request,reply,2500);
 if(expected&&(!ok||!elmCompleteResponses(reply.c_str(),ids,count))){
  fastPlans[slot].disabled=1;diagnosticLog.write("PERF","Contagem de respostas recusada; consulta normal restaurada.");
  if(synchronized){began=millis();ok=read(cmd,reply,2500);}
 }
 metricRtt=millis()-began;metricQueries.fetch_add(1);if(!ok)metricErrors.fetch_add(1);
 if(slot>=0&&!expected)elmObserve(&fastPlans[slot],ok?elmCompleteResponses(reply.c_str(),ids,count):0);
 return ok;
}
void ObdReader::publishCapabilities(){
 Event e={};e.type=OBD_CAPS;e.number=availableMask;e.detail=knownMask;
 if(queue)xQueueSend(queue,&e,pdMS_TO_TICKS(100));
}
void ObdReader::stop(const char *reason) {
 running=false;stopRequested=true;
 for(unsigned i=0;i<SIGNAL_COUNT;++i)sample(i,0,false);
 info(reason);
}
void ObdReader::linkDown(){
 txHandle=rxHandle=cccdHandle=0;discoveryReady=false;synchronized=true;
 availableMask=knownMask=0;publishCapabilities();stop("Adaptador Bluetooth desconectado.");
}
bool ObdReader::start() {
 running=false;availableMask=knownMask=0;publishCapabilities();
 for(unsigned i=0;i<SIGNAL_COUNT;++i)sample(i,0,false);
 metricProtocol=0;memset(&backoff,0,sizeof(backoff));
 if(stopRequested||!prepareTransport())return false;
 String reply;info("Inicializando ELM327 automaticamente...");
 const char *init[]={"ATZ","ATE0","ATL0","ATS0","ATH0","ATSP0"};
 for(unsigned i=0;i<sizeof(init)/sizeof(init[0]);++i){
  if(i==0)synchronized=true;
  if(!read(init[i],reply,i==0?4000:2000)){stop("ELM sem resposta. Confira conexao e ignicao.");return false;}
  String check=reply;check.toUpperCase();
  if(check.indexOf('?')>=0||check.indexOf("ERROR")>=0){
   diagnosticLog.format("ELM","Comando recusado: %s / %s",init[i],reply.c_str());
   if(i==0||i==4||i==5){stop("ELM recusou inicializacao. Veja MONITOR.");return false;}
   diagnosticLog.write("ELM","Opcao de formatacao recusada; usando parser compativel.");
  }
  if(stopRequested)return false;
 }
 info("Consultando sensores disponiveis na ECU...");
 uint32_t maps[3]={};uint8_t blocks=0;
 if(!read("0100",reply,12000)||!obdParsePid(reply.c_str(),0,4,&maps[0])){
  stop("ECU sem resposta OBD2. Confira ignicao e MONITOR.");return false;
 }
 blocks=1;
 for(unsigned page=1;page<3;++page){
  if(!(maps[page-1]&1)){
   for(unsigned j=page;j<3;++j)blocks|=1U<<j;
   break;
  }
  char cmd[8];snprintf(cmd,sizeof(cmd),"01%02X",page*32);
  if(read(cmd,reply,5000)&&obdParsePid(reply.c_str(),page*32,4,&maps[page]))blocks|=1U<<page;
  else {
   diagnosticLog.format("ERRO","Mapa PID %02X indisponivel; nao inferir suporte.",page*32);
   if(stopRequested)return false;
   // Re-sincroniza o ELM antes de continuar apenas com os mapas confirmados.
   synchronized=true;
   if(!read("AT",reply,2000)||reply.indexOf("OK")<0){stop("ELM sem sincronismo. Retome pelo MENU.");return false;}
   break;
  }
 }
 availableMask=signalCapabilities(maps,blocks);knownMask=signalKnown(blocks);
 baroSupported=(blocks&2)&&(maps[1]&(1UL<<13));baroValid=false;
 if(!baroSupported)availableMask&=~(1UL<<15);
 if(!(blocks&2))knownMask&=~(1UL<<15);
 if(baroSupported){
  uint32_t raw=0;
  if(read("0133",reply,2500)&&obdParsePid(reply.c_str(),0x33,1,&raw)){baroValue=raw;baroValid=true;baroAt=millis();}
  if(!synchronized&&!resync()){stop("ELM sem sincronismo apos pressao atmosferica.");return false;}
 }
 baroAttempt=millis();publishCapabilities();
 diagnosticLog.format("ECU","%u de %u sensores disponiveis.",signalCount(availableMask),SIGNAL_COUNT);
 batchEnabled=false;
 if(read("ATDPN",reply,1500)){unsigned protocol=dtcProtocol(reply.c_str());metricProtocol=protocol;batchEnabled=batchFallback.enable(protocol);}

 else if(!synchronized&&!resync()){stop("ELM sem sincronismo apos ATDPN.");return false;}
 if(read("ATAT1",reply,1500)&&reply.indexOf("OK")>=0)diagnosticLog.write("PERF","Temporizacao adaptativa ativa.");
 if(!synchronized&&!resync()){stop("ELM sem sincronismo na temporizacao.");return false;}
 memset(fastPlans,0,sizeof(fastPlans));racePoll=0;
 pollReset(&pollPlan);perfAt=millis();perfQueries=perfSamples=perfRtt=0;
 running=true;lastPoll=0;
 diagnosticLog.write("PERF",batchEnabled?"CAN: lotes de ate 6 PIDs; temperaturas a cada 2s.":"PIDs individuais sem atraso fixo; temperaturas a cada 2s.");
 info("Leitura ativa / adaptacao por resposta da ECU");
 return true;
}
void ObdReader::performance(unsigned samples,uint32_t elapsed){
 ++perfQueries;perfSamples+=samples;perfRtt=perfRtt?(perfRtt*3+elapsed)/4:elapsed;
 uint32_t window=millis()-perfAt;
 if(window>=5000){
  diagnosticLog.format("PERF","%.1f consultas/s | %.1f valores/s | RTT %lums | lote %u",
   perfQueries*1000.0/window,perfSamples*1000.0/window,(unsigned long)perfRtt,batchEnabled?6U:1U);
  perfAt=millis();perfQueries=perfSamples=0;
 }
}
void ObdReader::tick() {
 if(!running)return;
 if(stopRequested){stop();return;}
 if(!connected()){linkDown();return;}
 // O prompt da resposta anterior encerra cada transacao. Sem espera fixa de 250ms.
 if(millis()-lastPoll<1)return;
 uint32_t requested=selectedMask.load()|watchMask.load();
 if(watchMask.load()&(1UL<<15))requested|=1UL<<28;
 if(!racingMode.load()&&(requested&(1UL<<15))&&!(requested&(1UL<<28))&&baroSupported&&millis()-baroAttempt>=30000){
  String reply;uint32_t raw=0;baroAttempt=millis();
  if(read("0133",reply,2500)&&obdParsePid(reply.c_str(),0x33,1,&raw)){baroValue=raw;baroValid=true;baroAt=millis();}
  if(!synchronized&&!resync()){stop("ELM sem sincronismo na pressao atmosferica.");return;}lastPoll=millis();return;
 }
 if((requested&(1UL<<15))&&baroSupported)requested|=1UL<<7;
 uint32_t readyMask=sensorReadyMask(&backoff,millis());
 uint32_t pollMask=((requested|2UL)&availableMask&readyMask)&~(1UL<<15);
 unsigned ids[POLL_BATCH_MAX]={0};unsigned count=0;
 if(racingMode.load()){
  count=racingChoose(availableMask&readyMask,racePoll,batchEnabled,ids);
  count=alertRacingPoll(&pollPlan,watchMask.load(),availableMask&readyMask,millis(),racePoll++,batchEnabled,ids,count);
 }else count=pollChoose(&pollPlan,pollMask,millis(),batchEnabled?6:1,ids);
 if(!count)return;
 String reply;bool ok=false,decoded=false;
 if(count>1){
  char cmd[18]="01";size_t used=2;
  for(unsigned i=0;i<count;++i)used+=snprintf(cmd+used,sizeof(cmd)-used,"%02X",SIGNALS[ids[i]].pid);
  uint32_t began=millis();ok=timedRead(cmd,reply,ids,count);
  int32_t values[POLL_BATCH_MAX]={0};decoded=ok&&pollDecodeBatch(reply.c_str(),ids,count,values);
  performance(decoded?count:0,millis()-began);
  if(decoded){
   uint32_t now=millis();
   for(unsigned i=0;i<count;++i){sensorObserve(&backoff,ids[i],1,now);sample(ids[i],values[i],true);pollMark(&pollPlan,ids[i],now);}
   lastPoll=now;return;
  }
  // So usa lote quando a ECU devolve o conjunto completo sem ambiguidades.
  batchEnabled=false;
  batchFallback.reject();
  diagnosticLog.write("PERF","Lote recusado/incompleto. Retomando PID individual.");
  if(stopRequested){stop();return;}
  if(!synchronized&&!resync()){
   if(stopRequested){stop();return;}
   reconnectRequested=true;
   stop("Lote sem prompt. Reconectando em modo individual...");return;
  }
 }
 unsigned index=ids[0];char cmd[8];snprintf(cmd,sizeof(cmd),"01%02X",SIGNALS[index].pid);
 uint32_t began=millis();ok=timedRead(cmd,reply,&index,1);int32_t value=0;
 decoded=ok&&signalDecode(reply.c_str(),index,&value);
 performance(decoded?1:0,millis()-began);
 sensorObserve(&backoff,index,decoded,millis());sample(index,value,decoded);pollMark(&pollPlan,index,millis());lastPoll=millis();
 if(stopRequested){stop();return;}
 if(!ok&&!synchronized&&!resync()){stop("Timeout OBD. Retome pelo MENU.");return;}
 if(!decoded)diagnosticLog.format("PID","%s sem dados nesta resposta.",SIGNALS[index].label);
}

void ObdReader::identify() {
  bool wasRunning=running;
  if(!prepareTransport())return;
  String reply;
  if(read("ATI",reply,2500))info(reply.length()?reply.c_str():"ELM respondeu sem identificacao");
  else info("Sem resposta ATI do adaptador.");
  running=wasRunning;
}

bool ObdReader::dtcEvent(EventType type,unsigned category,uint32_t number,const char *message,bool valid){
 Event e={};e.type=type;e.detail=category;e.number=number;e.valid=valid;
 snprintf(e.text,sizeof(e.text),"%s",message);
 if(queue&&xQueueSend(queue,&e,pdMS_TO_TICKS(2000))==pdTRUE)return true;
 diagnosticLog.write("ERRO","Fila cheia ao publicar diagnostico.");return false;
}
void ObdReader::diagnose(){
 const bool resume=running;
 dtcEvent(DTC_BEGIN,0,0,"Preparando consulta...");
 if(diagnosticCancel){dtcEvent(DTC_FINISH,0,DTC_CANCELLED,"Consulta cancelada.");return;}
 if(!connected()){dtcEvent(DTC_FINISH,0,DTC_ERROR,"Conecte o adaptador OBD2.");return;}
 prepareStart();
 diagnosing=true;
 if(!running&&!start()){diagnosing=false;dtcEvent(DTC_FINISH,0,diagnosticCancel?DTC_CANCELLED:DTC_ERROR,"ECU sem resposta ou consulta cancelada. Confira MONITOR.");return;}
 running=false;info("Consultando falhas; indicadores retomam ao terminar.");
 String reply;bool ready=true;unsigned protocol=0,headers=0;
 auto control=[&](const char *cmd)->bool{
  if(!read(cmd,reply,2000))return false;
  String check=reply;check.trim();check.toUpperCase();return check.indexOf("OK")>=0&&check.indexOf('?')<0&&check.indexOf("ERROR")<0;
 };
 if(!read("ATDPN",reply,2000))ready=false;
 else protocol=dtcProtocol(reply.c_str());
 if(protocol==0)ready=false; // Nunca adivinha se existe byte de contagem CAN.
 if(ready&&protocol>=6&&protocol<=9){
  headers=(protocol==7||protocol==9)?8:3;
  ready=control("ATS1")&&control("ATD0")&&control("ATCAF1")&&control("ATH1");
 }else if(ready)ready=control("ATH0")&&control("ATS0");
 const char *commands[]={"03","07","0A"};
 if(ready&&!diagnosticCancel&&!stopRequested){
  dtcEvent(DTC_PROGRESS,0,0,"Consultando luz de injecao...");
  bool ok=read("0101",reply,8000);DtcResult result;
  if(ok){
   dtcParse(reply.c_str(),1,headers,&result);
   if(result.milKnown&&!result.malformed)
    dtcEvent(DTC_MIL,0,result.reported,result.milOn?"LIGADA":"APAGADA",true);
  }
  if(!ok&&!synchronized)ready=resync();
 }
 for(unsigned category=0;category<3;++category){
  if(diagnosticCancel||stopRequested){dtcEvent(DTC_RESULT,category,DTC_CANCELLED,"Consulta cancelada.");continue;}
  if(!ready){dtcEvent(DTC_RESULT,category,DTC_ERROR,"Sem sincronismo com o adaptador.");continue;}
  dtcEvent(DTC_PROGRESS,category,0,category==0?"Lendo codigos confirmados...":category==1?"Lendo codigos pendentes...":"Lendo codigos permanentes...");
  bool ok=read(commands[category],reply,8000);DtcResult result;
  unsigned state=DTC_ERROR;
  if(ok){
   dtcParse(reply.c_str(),category==0?3:category==1?7:10,headers,&result);
   state=dtcState(&result);
   for(unsigned i=0;i<result.count;++i){
    char ecu[12];if(headers)snprintf(ecu,sizeof(ecu),"%lX",(unsigned long)result.entries[i].ecu);else snprintf(ecu,sizeof(ecu),"LEGADO");
    if(!dtcEvent(DTC_ROW,category,result.entries[i].value,ecu,true))state=DTC_PARTIAL;
   }
   diagnosticLog.format("DTC","Modo %s: %u codigos / estado %u",commands[category],result.count,state);
  }else{
   state=diagnosticCancel||stopRequested?DTC_CANCELLED:DTC_ERROR;
   if(!synchronized)ready=resync();
  }
  dtcEvent(DTC_RESULT,category,state,"");
 }
 // Restaura o formato de sensores mesmo se usuario cancelar so o diagnostico.
 bool stopped=stopRequested.load();diagnosing=false;diagnosticCancel=false;stopRequested=false;
 bool restored=connected()&&(synchronized||resync());
 if(restored)restored=control("ATH0")&&control("ATS0");
 stopRequested=stopped;
 running=resume&&restored&&!stopped;
 if(!restored)info("Formato ELM nao restaurado. Retome leitura pelo MENU.");
 else info(running?"Diagnostico concluido; indicadores retomados.":"Diagnostico concluido; leitura de sensores parada.");
 dtcEvent(DTC_FINISH,0,restored?DTC_OK:DTC_ERROR,restored?"Consulta finalizada. Toque em um codigo para detalhes.":"Consulta encerrada. Confira MONITOR e retome leitura.");
}

// Mode 04 is sent once, only after an explicit UI confirmation and fresh ECU checks.
void ObdReader::clearFaults(){
 const bool resume=running;String reply;int rpm=-1,speed=-1;
 if(!connected()||diagnosticCancel||stopRequested){dtcEvent(DTC_CLEAR_FINISH,0,DTC_ERROR,"Limpeza cancelada ou adaptador desconectado.");return;}
 if(!running&&!start()){dtcEvent(DTC_CLEAR_FINISH,0,DTC_ERROR,"Nao foi possivel preparar a ECU.");return;}
 running=false;info("Verificando motor desligado e veiculo parado...");
 bool safe=read("010C",reply,3000)&&obdDecodeRpm(reply.c_str(),&rpm)&&rpm==0;
 safe=safe&&read("010D",reply,3000)&&obdDecodeSpeed(reply.c_str(),&speed)&&speed==0;
 if(!safe||diagnosticCancel||stopRequested){
  running=resume&&!stopRequested&&connected()&&synchronized;
  info(running?"Leitura retomada; limpeza bloqueada.":"Limpeza bloqueada; confira ignicao, motor e velocidade.");
  dtcEvent(DTC_CLEAR_FINISH,0,DTC_ERROR,"Bloqueado: ECU deve confirmar RPM 0 e velocidade 0.");return;
 }
 diagnosticLog.write("DTC","Limpeza confirmada pelo usuario. Enviando modo 04 uma vez.");
 DtcResult result={};bool ok=read("04",reply,10000);if(ok)dtcParse(reply.c_str(),4,0,&result);
 bool accepted=ok&&result.positive&&!result.negative&&!result.malformed;
 if(!synchronized)resync();
 running=resume&&!stopRequested&&connected()&&synchronized;
 info(running?"Leitura retomada apos limpeza.":"Limpeza encerrada; leitura pausada.");
 dtcEvent(DTC_CLEAR_FINISH,0,accepted?DTC_OK:DTC_ERROR,accepted?"ECU confirmou limpeza. Reconsultando falhas...":"Sem confirmacao da ECU. Nenhuma repeticao automatica.");
 if(accepted&&!stopRequested&&!diagnosticCancel)diagnose();
}
