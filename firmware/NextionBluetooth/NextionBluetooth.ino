#include "UiCommandQueue.h"
#include <Arduino.h>
#include <BluetoothSerial.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEClient.h>
#include <BLESecurity.h>
#include <Preferences.h>
#include <atomic>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include "Config.h"
#include "ConnectionFlow.h"
#include "Protocol.h"
#include "Types.h"
#include "ObdReader.h"
#include "Signals.h"
#include "PanelUi.h"
#include "ThemeUi.h"
#include "DiagnosticLog.h"
#include "DtcLibrary.h"
#include "PcTelemetry.h"
#include "NextionMaintenance.h"
#include "RaceEngine.h"
#include "ShiftLights.h"
#include "Product.h"
#include "SdUpdateEntry.h"
#include "MaintenanceInstall.h"
#include "SerialMemory.h"
#include "PanelProfiles.h"
#include "TripHistory.h"
#include "HmiGesture.h"
#include "UiSession.h"
#include "HmiControl.h"
#include "DemoEngine.h"
#include "PanelExperience.h"
#include "DecimalMark.h"
#include "RaceDisplay.h"
#include "PanelPolicy.h"
#include "IndicatorStats.h"
#include "CardReplacement.h"
#include "Economy.h"
#include "ServiceAgenda.h"
#include "FleetNumbers.h"
#include "ObservedFault.h"

#if !defined(CONFIG_IDF_TARGET_ESP32) || !defined(CONFIG_BT_SPP_ENABLED)
#error "Use ESP32 Dev Module com ESP32-WROOM-32. S2/S3/C3 nao possuem Bluetooth classico SPP."
#endif

// Somente um modo e inicializado por boot. Trocar CLASSICO/BLE salva e reinicia.
HardwareSerial Hmi(2);
BluetoothSerial SerialBT;
BLEClient *bleClient = nullptr;
Preferences preferences;
QueueHandle_t jobs, events;
std::atomic<bool> busy(false), cancelJob(false), pairing(false);
std::atomic<int> pairReply(-1);
std::atomic<uint32_t> pinNumber(1234);
RadioMode radioMode = CLASSIC;
bool useSSP = false, radioOK = false;
std::atomic<bool> radioBootDone{false};bool recorderBootStarted=false;
void bootMemory(const char *stage){Serial.printf("BOOT %s: heap=%lu largest=%lu min=%lu\n",stage,(unsigned long)heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),(unsigned long)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),(unsigned long)ESP.getMinFreeHeap());}
char pinCode[7] = "1234";
Device devices[MAX_DEVICES] = {};
int deviceCount = 0, offset = 0, selected = -1, activePage = 0;
bool linkUp = false, dirty = true;
BootReconnect bootReconnect={};
String dtcShown[24];int dtcTabShown=-1;
bool dtcClearModal=false,dtcModalPainted=false,freezeOpen=false,freezeBusy=false,kilometerOpen=false,kilometerBusy=false;
void renderLoading();void renderDtcModal();void diagnosticTap(int,int);
void renderFreeze();void freezeTap(int,int);void startFreeze();void invalidateFreeze();void resetFreezePaint();void resetKilometerPaint();void invalidateKilometers();void startKilometers();void kilometerTap(int,int);
void enqueue(JobType type,const Device *device=nullptr);
String statusText = "Inicializando sistema...", peerName = "Nenhum dispositivo conectado";
uint32_t pairStarted = 0, lastHeartbeat = 0, lastRender = 0, restartAt = 0;
CommandParser parser;
String pcUiObserved="";UiSession uiSession={};HmiControl hmiControl={};
bool renderFrame=false,frameAborted=false;unsigned frameBytes=0;
bool wifiHandoffPending=false;uint32_t wifiHandoffAt=0;
int settingsReturn=0;uint32_t lastNavRetry=0;
std::atomic<bool> demoRequested{false},demoActive{false},radioQuiescent{false};
DemoEngine demo={};
bool dataSession(){return linkUp||demoActive.load();}
static const char *UI_PAGES[]={"bluetooth","config","parear","painel1","painel2","painel3","painel4","painel5","painel6","sensores","monitor","menu","atualizar","diagnostico","falha","senha","racing","tempos","ajustes","concluido","sistema","perfis","nome","viagens","viagem","teste","alertas","alertcfg","avisos","aviso","aparencia","previa","ordem","economia","ecoconfig","manutencao","servico","servconfig","numero","veiculo"};
UiCommandQueue uiOutput;uint32_t uiOutputToken=0;int uiOutputPage=-1;
void wire(const String &s){Hmi.print(s);Hmi.write(255);Hmi.write(255);Hmi.write(255);}
void serviceUiOutput(){if(!uiOutput.pending())return;if(uiSession.waiting||uiOutputToken!=uiSession.token||uiOutputPage!=activePage||activePage!=uiSession.active){uiOutput.clear();return;}uint8_t packet[UiCommandQueue::MaxPacket];size_t size=0;unsigned sent=0,commands=0;while(commands<4&&sent<256&&uiOutput.front(packet,size)){if(Hmi.availableForWrite()<(int)size)return;Hmi.write(packet,size);uiOutput.pop(size);sent+=size;commands++;}}
bool deferUiCommand(const String&s){if(!uiOutput.pending()){uiOutputToken=uiSession.token;uiOutputPage=activePage;}if(s.length()+3>UiCommandQueue::MaxPacket){uint32_t at=millis();while(uiOutput.pending()&&millis()-at<750){serviceUiOutput();delay(1);}if(uiOutput.pending())return false;wire(s);return true;}uint32_t at=millis();while(!uiOutput.push(s.c_str(),s.length())){serviceUiOutput();if(millis()-at>=250)return false;delay(1);}return true;}


UpdateAccess updateAccess={};
String pairCode="",pairTitle="";
String authMessage="Digite a senha de atualizacao.";
uint32_t authRenderAt=0;
bool hmiV9=false,hmiV10=false,hmiV12=false,hmiLegacyDesign=false;
int arcShown=-1,logReturnPage=11,selectionReturnPage=11;
String designHeaderShown="",cfgShownPin="",cfgInfoShown="";
int cfgMode=0,cfgShownMode=-1,cfgShownSSP=-1;String cfgPin="1234";bool cfgSSP=false,cfgEditing=false;
static const unsigned SELECT_ORDER[SIGNAL_COUNT]={0,1,2,3,4,8,6,5,7,15,9,13,16,28,10,11,12,14,17,18,19,20,21,22,23,24,25,26,27,29,30};
RaceEngine racing={};
uint32_t raceSavedRevision=0,raceSaveAt=0,lastRaceDraw=0;
String raceShown[28],raceClockShown="";
RaceDeleteConfirm raceDeleteConfirm={};bool raceZeroDisplay=false;
uint16_t raceColors[28]={};
int shiftShown=-1;unsigned shiftLevelShown=0;
ObdReader obd(SerialBT,bleClient,radioMode);
int liveRpm=-1,liveSpeed=-1;
bool obdReading=false;
String obdStatus="Aguardando conexao Bluetooth.",obdRaw="";
uint32_t rpmUpdated=0,speedUpdated=0;
bool logLive=true;
uint32_t logEnd=0,logFirst=1,logLast=0,logRevision=0,logRenderAt=0;
String shownLogs[8],shownLogHeader="",shownMetric="";



HmiGesture touchGesture={};
String driveShown[24];
ExperienceStore experienceStore={};PanelExperience styleDraft={};
AlertRuntime alertRuntime={};AlertHistory alertHistory={},realAlertHistory={};AlertRule alertDraft={};
bool alertManualPause=false;
bool styleEditing=false,experienceDemo=false,alertExpected=false,alertHistoryDirty=false,profilesDirty=false;
bool experienceChrome=false,previewDecorated=false,alertHistoryTab=false;
int styleAppliedBrightness=-1,alertEditing=0,alertReturn=18,orderSelected=-1,demoFaultRule=-1;
unsigned alertConfigPage=0,alertListPage=0,orderPage=0,lastExperienceSlot=EXPERIENCE_FREE;
uint32_t alertLastDataAt=0,alertBoot=0,alertHistorySavedAt=0,experienceDrawAt=0,demoFaultUntil=0,alertDetailId=0,experienceTickAt=0;
String experienceShown[24],bannerShown="",experienceHint="";uint16_t experienceColors[24]={};
EconomyStore economyStore={},realEconomyStore={};EconomyRuntime economy={},realEconomy={};EconomyConfig ecoDraft={};
AgendaStore agendaStore={},realAgendaStore={};AgendaRuntime agendaRuntime={},realAgendaRuntime={};FleetClock vehicleClock={},realVehicleClock={};ServiceItem serviceDraft={};
bool fleetDemo=false,fleetDirty=false,fleetNaming=false,fleetNumDate=false,fleetReplaceInput=false;
unsigned servicePage=0,serviceSelected=0,fleetNumKind=0,fleetNumDecimals=0,fleetShownReminders=0;
int fleetNumReturn=34;uint32_t fleetNumMax=0,fleetTickAt=0,fleetSavedAt=0,fleetDrawAt=0,fleetSpeedAt=0,registerUntil=0,resetEconomyUntil=0;
String fleetInput="",fleetNumTitle="",fleetNumHelp="",fleetHint="";
uint32_t fleetWatchMask();bool fleetHeader(String &,uint16_t &);bool handleFleet(const String &);
void saveFleet();
PanelExperience &currentExperience();
const PanelExperience &visibleExperience();
int themeSent=-1;
unsigned themeIndex(){return visibleExperience().accent<4?visibleExperience().accent:0;}
uint16_t themeAccent(){return experienceAccent(themeIndex());}
void saveProfiles();void saveExperience();void pauseAlerts();
void cloneExperience(unsigned,unsigned);void resetExperienceSlot(unsigned);
void demoAlterAlerts();bool demoAlertsFreeze();

uint32_t speedPeriod=0,lastSpeedEventAt=0;
void command(const String &s) {
 bool graphic=s.startsWith("pic ")||s.startsWith("fill ")||s.startsWith("draw ")||s.startsWith("line ")||s.startsWith("xstr ");
 if(graphic&&(!renderFrame||!uiCanDraw(&uiSession)||activePage!=uiSession.active))return;
 if(renderFrame)frameBytes+=s.length()+3;
 // Uma transicao nunca recebe propriedades ou desenhos destinados a pagina anterior.
 if(uiSession.waiting&&!s.startsWith("hb="))return;
 if(uiOutput.pending()||(renderFrame&&frameBytes>768)){if(!deferUiCommand(s)){frameAborted=true;dirty=true;}return;}
 wire(s);
}
void text(const char *name, const String &s, size_t maxLen = 54) {
  command(String(name) + ".txt=\"" + safeText(s,maxLen) + "\"");
}
void status(const String &s) { statusText=s; dirty=true; Serial.println(s);diagnosticLog.write("SYS",s.c_str()); }
void post(EventType type, const char *s = "", uint32_t number = 0, const Device *d = nullptr) {
  if(type!=FOUND && s[0])diagnosticLog.write("BT",s);
  Event e = {}; e.type=type; e.number=number;
  snprintf(e.text,sizeof(e.text),"%s",s); if(d) e.device=*d;
  // Publicacoes de controle tem prioridade sobre a lista de dispositivos.
  if(xQueueSend(events,&e,type==FOUND ? 0 : pdMS_TO_TICKS(300))!=pdTRUE) Serial.println("Fila de eventos cheia");
}
void requestPair(uint32_t code) {
  pairReply=-1; pairing=true; post(PAIR_REQUEST,"Confirme o codigo nos dois aparelhos",code);
}
class BleSecurity : public BLESecurityCallbacks {
  uint32_t onPassKeyRequest() override { return pinNumber.load(); }
  void onPassKeyNotify(uint32_t code) override { post(PASSKEY_DISPLAY,"Digite este codigo no outro aparelho",code); }
  bool onSecurityRequest() override { return true; }
  bool onConfirmPIN(uint32_t code) override {
    requestPair(code); uint32_t start=millis();
    while(millis()-start<PAIR_TIMEOUT_MS && pairReply.load()<0 && !cancelJob.load()) vTaskDelay(pdMS_TO_TICKS(25));
    bool accepted=pairReply.load()==1; pairing=false; return accepted;
  }
  void onAuthenticationComplete(esp_ble_auth_cmpl_t auth) override {
    post(EV_STATUS,auth.success ? "Pareamento BLE concluido" : "Pareamento BLE recusado ou falhou");
  }
};
BleSecurity bleSecurity;
class BleFound : public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice d) override {
    Device result={};
    snprintf(result.name,sizeof(result.name),"%s",d.haveName() ? d.getName().c_str() : "BLE sem nome");
    snprintf(result.mac,sizeof(result.mac),"%s",d.getAddress().toString().c_str());
    result.rssi=d.getRSSI(); result.addrType=d.getAddressType(); post(FOUND,"",0,&result);
  }
};
BleFound bleFound;

bool initializeRadio() {
  diagnosticLog.write("SYS",radioMode==CLASSIC?"Iniciando Bluetooth classico":"Iniciando BLE / seguranca preservada");
  if(radioMode==CLASSIC) {
    if(useSSP) SerialBT.enableSSP(true,true); else SerialBT.disableSSP();
    SerialBT.onConfirmRequest([](uint32_t n){requestPair(n);});
    SerialBT.onKeyRequest([](){SerialBT.respondPasskey(pinNumber.load());});
    SerialBT.onAuthComplete([](bool ok){post(EV_STATUS,ok ? "Pareamento classico concluido" : "PIN ou pareamento recusado");});
    if(!SerialBT.begin(LOCAL_BT_NAME,true,true)) return false;
    if(!useSSP) SerialBT.setPin(pinCode,strlen(pinCode));
  } else {
    BLEDevice::init(LOCAL_BT_NAME);
    BLEDevice::setSecurityCallbacks(&bleSecurity);
    BLEDevice::setCustomGattcHandler(ObdReader::gattEvent);
    BLESecurity::setAuthenticationMode(ESP_LE_AUTH_REQ_SC_BOND);
    BLESecurity::setCapability(ESP_IO_CAP_IO);
    BLESecurity::setPassKey(true,pinNumber.load());
    BLEScan *scan=BLEDevice::getScan(); scan->setAdvertisedDeviceCallbacks(&bleFound);
    scan->setActiveScan(true); scan->setInterval(100); scan->setWindow(80);
    bleClient=BLEDevice::createClient();
  }
  return true;
}
// V8: estado do painel e selecao persistente.
uint32_t selectedSignals=DEFAULT_SIGNAL_MASK,pidAvailable=0,pidKnown=0,selectionSaveAt=0;
unsigned panelPage=0,selectorPage=0;
struct SensorValue {int32_t value=0;uint32_t at=0;bool valid=false;};
SensorValue readings[SIGNAL_COUNT];
IndicatorStats realIndicators[SIGNAL_COUNT]={},demoIndicators[SIGNAL_COUNT]={};
extern bool recordingUiOpen;extern String recordingHeader;
bool recordingTouchPage();bool recordingTap(int,int);bool recorderCommand(const String&);bool recorderPcSend();
void recordingRender();void recordingRenderHeader();bool recordingNeedsFrame();bool recordingSwipe(int);
bool indicatorOpen=false,indicatorDrawn=false;unsigned indicatorId=0;
uint32_t indicatorDrawAt=0,indicatorRepairAt=0,indicatorResetUntil=0;
String indicatorShown[4],indicatorResetShown="";
IndicatorStats *activeIndicators(){return demoActive?demoIndicators:realIndicators;}
void renderIndicator();void indicatorTap(int,int);
namespace DtcLibraryUi{bool opened();void cancel();void open();void openEntry(uint16_t);void render();void tap(int,int);bool shortcut(int,int);void systemButton();}
void indicatorText(unsigned,unsigned,unsigned,unsigned,const String &,uint16_t,uint16_t);
bool replacementMode=false;unsigned replacementOld=0,replacementChoice=0;
uint32_t replacementMask=0;int replacementProfile=-1;
bool replacementHeading=false,replacementAwaitPress=false;
void openReplacement(int,int);
std::atomic<uint32_t> autoStartAt{0};
std::atomic<bool> disconnectRequested{false};
String cardValues[6],cardLabels[6],cardUnits[6],optionLabels[8],optionInfo[8];
int optionChecks[8]={-1,-1,-1,-1,-1,-1,-1,-1};
String shownStatus="",shownConn="",shownPager="";
bool navDrawn=false,connectionExplicit=false;
uint32_t panelRepairAt=0;
void showPanel();
static const char *SHORT_LABELS[SIGNAL_COUNT]={"ROTACAO","VELOCIDADE","TEMP. MOTOR","TEMP. OLEO","TEMP. ADM.","BORBOLETA","CARGA MOTOR","MAP ABSOLUTO","TENSAO ECU","FLUXO MAF","AVANCO IGN.","COMBUSTIVEL","TEMPO MOTOR","PRESS. COMB.","TEMP. EXTERNA","TURBO RELATIVO","PRESS. RAIL","STFT B1","LTFT B1","BORBOLETA B","PEDAL D","PEDAL E","EGR COMAND.","ERRO EGR","PURGA EVAP","CATALIS. B1","CATALIS. B2","CONSUMO HOR.","PRESS. ATM.","DIST. MIL","PRESS. OLEO"};
bool panelVisible(){return activePage>=3&&activePage<=8;}
void resetUi(){
 uiOutput.clear();
 // Recorder overlay is closed by navigation; persisted recordings continue.

 resetKilometerPaint();resetFreezePaint();
 bootReconnect.painted=0;dtcModalPainted=false;dtcTabShown=-1;for(auto &v:dtcShown)v="\x01";
 experienceChrome=previewDecorated=false;bannerShown="";for(auto &v:experienceShown)v="\x01";for(auto &v:experienceColors)v=0;
 shiftShown=-1;arcShown=-1;designHeaderShown="";cfgShownMode=cfgShownSSP=-1;cfgShownPin="";cfgInfoShown="";
 for(auto &v:driveShown)v="\x01";
 for(auto &s:raceShown)s="\x01";for(auto &c:raceColors)c=0;raceClockShown="";
 for(auto &v:cardValues)v="\x01";for(auto &v:cardLabels)v="\x01";for(auto &v:cardUnits)v="\x01";
 for(auto &v:optionLabels)v="\x01";for(auto &v:optionInfo)v="\x01";for(auto &v:optionChecks)v=-1;
 for(auto &v:shownLogs)v="\x01";shownLogHeader="";shownMetric="";
 shownStatus="";shownConn="";shownPager="";navDrawn=false;panelRepairAt=0;indicatorDrawn=false;for(auto &v:indicatorShown)v="\x01";indicatorResetShown="";replacementHeading=false;
}
unsigned selectedList(unsigned *out){
 return experienceList(&currentExperience(),selectedSignals,out);
}
void navigate(const String &name,int id){
 DtcLibraryUi::cancel();
 if(kilometerOpen){if(kilometerBusy)obd.cancelDiagnostics();kilometerOpen=false;}
 if(freezeOpen){if(freezeBusy)obd.cancelDiagnostics();freezeOpen=false;}
 recordingUiOpen=false;indicatorOpen=false;indicatorResetUntil=0;dtcClearModal=false;
 int target=uiRoute(id,dataSession());if(target!=12)wifiHandoffPending=false;
 if(target!=9)replacementMode=false;
 if(panelConnectionRedirect(target,dataSession(),connectionExplicit)){showPanel();return;}
 if(target!=0)connectionExplicit=false;
 if(target!=17)raceDeleteConfirm.armed=0;
 if(fleetNaming&&target!=22)fleetNaming=false;
 if(activePage==9&&target!=9&&selectionSaveAt)persistSelection();
 if(styleEditing&&(target<30||target>32)){styleEditing=false;styleAppliedBrightness=-1;}
 if(target==12&&!updateGranted(&updateAccess,millis()))target=18;
 if(target==15&&!updateAccess.active)target=18;
 if(target==2&&!pairing)target=0;
 if(target!=12&&target!=15)updateClear(&updateAccess);
 unsigned nextTheme=styleEditing&&target>=30&&target<=32?styleDraft.accent:currentExperience().accent;
 uiRequest(&uiSession,target,millis());activePage=-1;renderFrame=false;touchGesture={};
 resetUi();dirty=true;
 if(hmiV12){themeSent=nextTheme;wire("theme="+String(nextTheme));}
 wire("navid="+String(uiSession.token));wire("page "+String(UI_PAGES[target]));
}
void showPanel(){
 if(hmiV12&&racing.enabled){
  if(raceSavedRevision!=racing.revision)saveRacing();
  raceEnable(&racing,0);obd.setRacing(false);diagnosticLog.write("RACE","Retorno ao painel: selecao normal restaurada.");
 }
 if(!dataSession()){navigate("bluetooth",0);return;}
 unsigned ids[SIGNAL_COUNT];unsigned total=selectedList(ids),pages=(total+5)/6;
 if(!total){selectedSignals=DEFAULT_SIGNAL_MASK;total=2;pages=1;}
 if(panelPage>=pages)panelPage=pages-1;
 unsigned count=min(6U,total-panelPage*6);
 navigate("painel"+String(count),count+2);
}
void persistSelection(){
 if(preferences.putUInt("selmask",selectedSignals)!=4)diagnosticLog.write("ERRO","Nao foi possivel salvar a selecao na flash.");
 selectionSaveAt=0;
 if(profilesDirty){saveProfiles();profilesDirty=false;}
}
void picture(unsigned x,unsigned y,unsigned id){if(id<THEME_BASE_COUNT)id=THEME_PICS[themeIndex()][id];if(id>=UI_RESOURCE_COUNT||x+ASSET_SIZE[id][0]>480||y+ASSET_SIZE[id][1]>320){frameAborted=true;return;}command("pic "+String(x)+","+String(y)+","+String(id));}
void drawDecimal(unsigned x,unsigned y,const DigitSet &g){
 DecimalMark m=decimalMarkGeometry(g.dot,g.h);
 command("fill "+String(x)+","+String(y)+","+String(g.dot)+","+String(g.h)+","+String(UI_CARD));
 command("fill "+String(x+m.x)+","+String(y+m.y)+","+String(m.w)+","+String(m.h)+","+String(themeAccent()));
 command("line "+String(x+m.x+m.w-1)+","+String(y+m.y+m.h-1)+","+String(x+m.tailX)+","+String(y+m.tailY)+","+String(themeAccent()));
 command("line "+String(x+m.x+m.w-2)+","+String(y+m.y+m.h-1)+","+String(x+m.tailX)+","+String(y+m.tailY-1)+","+String(themeAccent()));
}
const DigitSet*panelNumberGlyphs(unsigned slot,const String&s,unsigned&width){
 const UiBox&box=VALUE_BOXES[activePage-3][slot];unsigned firstSet=activePage==3?0:activePage==4?1:2;
 for(unsigned gi=firstSet;gi<DIGIT_COUNT;++gi){const auto&g=DIGITS[gi];unsigned candidate=0;
  for(unsigned i=0;i<s.length();++i)candidate+=s[i]=='.'?g.dot:g.w;
  if(candidate<=box.w&&g.h<=box.h){width=candidate;return &g;}
 }return nullptr;
}
void drawNumber(unsigned slot,const String &value){
 const UiBox &box=VALUE_BOXES[activePage-3][slot];String name="tV"+String(slot);
 auto choose=[&](const String&s,unsigned&width){return panelNumberGlyphs(slot,s,width);};
 unsigned width=0;const DigitSet *chosen=choose(value,width);
 if(!chosen){text(name.c_str(),value,16);command("vis "+name+",1");return;}
 bool previousNumeric=cardValues[slot].startsWith("N:");
 String previous=previousNumeric?cardValues[slot].substring(2):"";
 unsigned oldWidth=0;const DigitSet *oldSet=previousNumeric?choose(previous,oldWidth):nullptr;
 bool sameCells=oldSet&&oldSet->first==chosen->first&&oldWidth==width&&previous.length()==value.length();
 if(sameCells)for(unsigned i=0;i<value.length();++i)if((value[i]=='.')!=(previous[i]=='.'))sameCells=false;
 // Oculta o componente nativo antes do desenho. .txt="" pode repintar seu
 // fundo depois dos sprites, apagando o primeiro digito ou a virgula.
 // Visibility is staged for all cards by renderPanel before any sprite.
 if(!sameCells)command("fill "+String(box.x)+","+String(box.y)+","+String(box.w)+","+String(box.h)+","+String(UI_CARD));
 unsigned x=box.x+(box.w-width)/2,y=box.y+(box.h-chosen->h)/2;
 for(unsigned i=0;i<value.length();++i){
  char ch=value[i];unsigned glyph=ch=='.'?10:ch=='-'?11:(unsigned)(ch-'0');
  if(glyph>11)continue;
  if(ch=='.')drawDecimal(x,y,*chosen);
  else picture(x,y,chosen->first+glyph); // Todos os digitos, inclusive zeros estaveis.
  x+=ch=='.'?chosen->dot:chosen->w;
 }
}

void driveText(const char *,const String &,unsigned);
String profileTitle();
void renderPanel(){
 unsigned ids[SIGNAL_COUNT];unsigned total=selectedList(ids),pages=(total+5)/6;
 if(!total||panelPage*6>=total)return;
 unsigned count=min(6U,total-panelPage*6);
 bool repair=!navDrawn||panelRepairDue(millis(),panelRepairAt),nativeChanged=false;
 if(repair)panelRepairAt=millis();
 if(!navDrawn){
  // Persistent native captions survive component refreshes; bitmap values follow later.
  // Basic Nextion geometry is fixed. Disable original header hotspots and
  // paint/route the compact pager together with REC in recordingRenderHeader.
  command("tsw hPrev,0");command("tsw hNext,0");command("vis tPager,0");
  navDrawn=true;nativeChanged=true;
 }
 String values[6],keys[6];bool numeric[6]={};
 // Complete all native property/visibility operations before painting any digits.
 for(unsigned slot=0;slot<count;++slot){
  unsigned index=ids[panelPage*6+slot];String label=String(index),n=String(slot);
  if(label!=cardLabels[slot]||repair){
   String name="tLabel"+n;text(name.c_str(),SHORT_LABELS[index],38);
   command(name+".pco=42260");command("vis "+name+",1");cardLabels[slot]=label;nativeChanged=true;
  }
  if(label!=cardUnits[slot]||repair){
   String name="tUnit"+n;text(name.c_str(),SIGNALS[index].unit,24);
   command(name+".pco=65535");command("vis "+name+",1");cardUnits[slot]=label;nativeChanged=true;
  }
  if((pidKnown&(1UL<<index))&&!(pidAvailable&(1UL<<index)))values[slot]="SEM PID";
  else if(obdReading&&!(pidKnown&(1UL<<index)))values[slot]="SEM INFO";
  else if(readings[index].valid){char buffer[24];signalFormat(index,readings[index].value,buffer,sizeof(buffer));values[slot]=buffer;unsigned width=0;numeric[slot]=panelNumberGlyphs(slot,values[slot],width)!=nullptr;}
  else values[slot]="---";
  keys[slot]=String(numeric[slot]?"N:":"T:")+values[slot];
  String name="tV"+n;
  if(numeric[slot]){if(!cardValues[slot].startsWith("N:")){command("vis "+name+",0");nativeChanged=true;}}
  else if(keys[slot]!=cardValues[slot]||repair){text(name.c_str(),values[slot],18);command("vis "+name+",1");nativeChanged=true;}
 }
 for(unsigned slot=0;slot<count;++slot){
  if(numeric[slot]&&(keys[slot]!=cardValues[slot]||repair||nativeChanged))drawNumber(slot,values[slot]);
  cardValues[slot]=keys[slot];
 }
 if(nativeChanged||repair){
  for(unsigned slot=0;slot<count;++slot){unsigned index=ids[panelPage*6+slot];
   if(!currentExperience().compact&&(index==2||index==3||index==4||index==8)){
    const UiBox&box=UNIT_BOXES[activePage-3][slot];unsigned x=box.x+box.w-15,y=box.y+(box.h-14)/2;
    if(index==8){command("draw "+String(x)+","+String(y+3)+","+String(x+11)+","+String(y+11)+","+String(themeAccent()));command("fill "+String(x+12)+","+String(y+5)+",2,4,"+String(themeAccent()));}
    else{command("draw "+String(x+4)+","+String(y)+","+String(x+8)+","+String(y+9)+","+String(themeAccent()));command("cirs "+String(x+6)+","+String(y+10)+",3,"+String(themeAccent()));}
   }
  }
  recordingHeader="";
 }
}

// Janela sobre o painel atual: preserva a IHM e mantem a leitura em outra tarefa.
void indicatorText(unsigned x,unsigned y,unsigned w,unsigned h,const String &value,uint16_t color=65535,uint16_t bg=UI_CARD){
 command("xstr "+String(x)+","+String(y)+","+String(w)+","+String(h)+",0,"+String(color)+","+String(bg)+",1,1,1,\""+safeText(value,38)+"\"");
}
void indicatorNumber(const UiBox &box,const String &value){
 command("fill "+String(box.x)+","+String(box.y)+","+String(box.w)+","+String(box.h)+","+String(UI_CARD));
 unsigned width=0;const DigitSet *g=nullptr;
 for(unsigned i=6;i<DIGIT_COUNT;++i){const auto &candidate=DIGITS[i];unsigned w=0;
  for(unsigned k=0;k<value.length();++k)w+=value[k]=='.'?candidate.dot:candidate.w;
  if(w<=box.w&&candidate.h<=box.h){g=&candidate;width=w;break;}
 }
 if(!g){indicatorText(box.x,box.y,box.w,box.h,value);return;}
 unsigned x=box.x+(box.w-width)/2,y=box.y+(box.h-g->h)/2;
 for(unsigned k=0;k<value.length();++k){char c=value[k];unsigned glyph=c=='.'?10:c=='-'?11:c-'0';
  if(glyph>11)continue;
  if(c=='.')drawDecimal(x,y,*g);else picture(x,y,g->first+glyph);
  x+=c=='.'?g->dot:g->w;
 }
}
void renderIndicator(){
 if(!indicatorOpen||!panelVisible()||indicatorId>=SIGNAL_COUNT)return;
 const unsigned x[4]={20,246,20,246},y[4]={82,82,154,154};
 static const char *labels[]={"ATUAL","MAXIMO","MINIMO","MEDIA"};
 const auto &def=SIGNALS[indicatorId];const auto &stats=activeIndicators()[indicatorId];
 if(!indicatorDrawn){
  unsigned count=activePage-2;
  for(unsigned i=0;i<count;++i){command("vis tV"+String(i)+",0");command("vis tLabel"+String(i)+",0");command("vis tUnit"+String(i)+",0");}
  command("fill 12,44,456,226,"+String(UI_BG));command("draw 12,44,467,269,"+String(themeAccent()));
  indicatorText(22,49,390,25,def.label,themeAccent(),UI_BG);indicatorText(432,49,28,25,"X",65535,UI_BG);
  command("line 20,77,459,77,"+String(UI_LINE));
  for(unsigned i=0;i<4;++i){
   command("fill "+String(x[i])+","+String(y[i])+",214,68,"+String(UI_CARD));
   command("draw "+String(x[i])+","+String(y[i])+","+String(x[i]+213)+","+String(y[i]+67)+","+String(UI_LINE));
   indicatorText(x[i]+5,y[i]+2,204,18,String(labels[i])+" / "+def.unit,i?38066:65535);
   indicatorShown[i]="\x01";
  }
  command("draw 20,235,137,264,"+String(UI_LINE));indicatorText(22,239,114,22,"Voltar");
  indicatorText(146,239,188,22,demoActive?"MODO TESTE":"Sessao atual",demoActive?themeAccent():38066,UI_BG);
  indicatorResetShown="";indicatorDrawn=true;
 }
 String values[4];char buffer[32];
 bool available=!(pidKnown&(1UL<<indicatorId))||!!(pidAvailable&(1UL<<indicatorId));
 if(available&&readings[indicatorId].valid){signalFormat(indicatorId,readings[indicatorId].value,buffer,sizeof(buffer));values[0]=buffer;}else values[0]="---";
 if(stats.count){signalFormat(indicatorId,stats.high,buffer,sizeof(buffer));values[1]=buffer;signalFormat(indicatorId,stats.low,buffer,sizeof(buffer));values[2]=buffer;}
 else values[1]=values[2]="---";
 indicatorMean(&stats,def.decimals,buffer,sizeof(buffer));values[3]=buffer;
 bool repair=millis()-indicatorRepairAt>=1000;
 if(repair)indicatorRepairAt=millis();
 for(unsigned i=0;i<4;++i)if(values[i]!=indicatorShown[i]||repair){
  UiBox box={(uint16_t)(x[i]+7),(uint16_t)(y[i]+23),200,42};indicatorNumber(box,values[i]);indicatorShown[i]=values[i];
 }
 String reset=indicatorResetUntil?"Confirmar":"Zerar";
 if(reset!=indicatorResetShown){command("fill 342,235,118,30,"+String(themeAccent()));indicatorText(344,239,114,22,reset,UI_BG,themeAccent());indicatorResetShown=reset;}
 indicatorDrawAt=millis();
}
void indicatorTap(int x,int y){
 if(!panelVisible()||!dataSession())return;
 if(indicatorOpen){
  unsigned action=indicatorPopupAt(x,y);
  if(action==INDICATOR_CLOSE){showPanel();return;}
  if(action==INDICATOR_RESET){
   uint32_t now=millis();
   if(indicatorResetUntil&&static_cast<int32_t>(now-indicatorResetUntil)<0){indicatorClear(&activeIndicators()[indicatorId]);indicatorResetUntil=0;for(auto &v:indicatorShown)v="\x01";}
   else indicatorResetUntil=now+4000;
   dirty=true;
  }
  return;
 }
 int slot=indicatorCardAt(activePage,x,y);if(slot<0)return;
 unsigned ids[SIGNAL_COUNT],total=selectedList(ids),at=panelPage*6+(unsigned)slot;
 if(at>=total)return;
 indicatorId=ids[at];indicatorOpen=true;indicatorDrawn=false;indicatorResetUntil=0;dirty=true;
}


String raceTime(uint32_t ms){char value[24];raceFormatTime(ms,ms!=0,value,sizeof(value));return value;}
static const char *RACE_NAMES[RACE_COUNT]={"0-60","0-100","100-200","1/8 MILHA","1/4 MILHA"};
void raceText(const char *name,const String &value,unsigned slot,uint16_t color=65535){
 if(slot>=28)return;
 if(raceShown[slot]!=value){String localized=value;localized.replace('.',',');text(name,localized,56);raceShown[slot]=value;}
 if(raceColors[slot]!=color){command(String(name)+".pco="+String(color));raceColors[slot]=color;}
}
void saveRacing(){
 if(demoActive)return;
 RaceStore stored;raceStore(&racing,&stored);
 if(preferences.putBytes("race_v1",&stored,sizeof(stored))==sizeof(stored)){
  raceSavedRevision=racing.revision;diagnosticLog.write("RACE","Ultimos e melhores tempos salvos.");
 }else diagnosticLog.write("ERRO","Nao foi possivel salvar tempos Racing.");
 raceSaveAt=millis()+5000;
}
void raceClock(const String &value){
 if(value==raceClockShown)return;
 const UiBox &box=RACE_CLOCK_BOX;
 auto choose=[&](const String &s,unsigned &width)->const DigitSet*{
  for(unsigned i=1;i<DIGIT_COUNT;++i){const auto &g=DIGITS[i];unsigned w=0;
   for(unsigned k=0;k<s.length();++k)w+=s[k]=='.'?g.dot:g.w;
   if(w<=box.w&&g.h<=box.h){width=w;return &g;}
  }return nullptr;
 };
 unsigned width=0,ow=0;bool numeric=value!="---";
 const DigitSet *g=numeric?choose(value,width):nullptr;
 const DigitSet *old=raceClockShown!=""&&raceClockShown!="---"?choose(raceClockShown,ow):nullptr;
 bool same=g&&old&&g->first==old->first&&width==ow&&value.length()==raceClockShown.length();
 if(same)for(unsigned i=0;i<value.length();++i)if((value[i]=='.')!=(raceClockShown[i]=='.'))same=false;
 if(!same){command("fill "+String(box.x)+","+String(box.y)+","+String(box.w)+","+String(box.h)+","+String(UI_CARD));}
 if(g){
  unsigned x=box.x+(box.w-width)/2,y=box.y+(box.h-g->h)/2;
  for(unsigned i=0;i<value.length();++i){
   char c=value[i];unsigned id=c=='.'?10:c=='-'?11:c-'0';
   if(c=='.')drawDecimal(x,y,*g);
   // Repinta tambem o zero e os digitos que nao mudaram; repara um glifo perdido.
   else picture(x,y,g->first+id);
   x+=c=='.'?g->dot:g->w;
  }
  }else{
  // O componente nativo fica oculto para nao apagar os sprites por refresh.
  const auto &blank=DIGITS[1];unsigned x=box.x+(box.w-3*blank.w)/2;
  for(unsigned i=0;i<3;++i)picture(x+i*blank.w,box.y+(box.h-blank.h)/2,blank.first+11);
 }
 raceClockShown=value;
}
void renderShiftLights(uint32_t now){
 bool valid=dataSession()&&obdReading&&readings[0].valid&&now-readings[0].at<=1500;
 unsigned level=shiftLevelFor(shiftLevelShown,readings[0].value,valid,currentExperience().shiftRpm);
 unsigned mask=shiftMask(level);
 for(unsigned i=0;i<6;++i){
  unsigned bit=1U<<i;if(shiftShown>=0&&((unsigned)shiftShown&bit)==(mask&bit))continue;
  picture(21+i*44,50,LIGHT_FIRST+((mask&bit)?6:0)+i);
 }
 shiftShown=mask;shiftLevelShown=level;
}

void renderRacing(){
 if(activePage==17){
  for(unsigned i=0;i<RACE_COUNT;++i){
   String last="tLast"+String(i),best="tBest"+String(i),trap="tTrap"+String(i);
   raceText(last.c_str(),raceTime(racing.records[i].lastMs)+" s",i*3);
   raceText(best.c_str(),raceTime(racing.records[i].bestMs)+" s",i*3+1,65504);
   String speed=racing.records[i].lastTrap10?String(racing.records[i].lastTrap10/10.0,1):"---";
   (void)trap;(void)speed;
  }
  raceText("tHistoryHint",raceDeleteConfirm.armed?"Toque Confirmar para apagar todos os tempos.":"Distancias estimadas por OBD. Exclusao com confirmacao.",20,64512);
  raceText("tClearHistory",raceDeleteConfirm.armed?"Confirmar":"Apagar historico",21,63488);return;
 }
 uint32_t now=millis();
 renderShiftLights(now);
 bool fresh=racing.valid&&now-racing.lastAt<=RACE_GAP_MS;
 bool ready=fresh&&racing.ready;
 raceText("tReady",ready?"READY":"NOT READY",0,ready?2016:63488);
 String state;
 if(!dataSession())state="Conecte o OBD2 ou ative o Modo Teste.";
 else if(!obdReading)state="Aguardando leitura. Retome pelo MENU do painel.";
 else if((pidKnown&(1UL<<1))&&!(pidAvailable&(1UL<<1)))state="ECU nao oferece o PID de velocidade.";
 else if(!fresh||racing.reason==1)state="SEM DADOS / medicao interrompida. Aguarde e pare.";
 else if(racing.reason==3)state="Velocidade inconsistente. Pare para rearmar.";
 else if(racing.running||racing.rolling)state="CRONOMETRANDO / velocidade OBD / estimado";
 else if(ready)state="PARADO / acelere para iniciar automaticamente";
 else state="NOT READY / pare para medir 0-100";
 raceText("tStatus",state,1,64512);
 raceText("tSpeed",fresh?String(racing.lastSpeed)+" km/h":"---",2);
 if(hmiV12)raceText("tRate",currentExperience().compact?"":fresh&&speedPeriod?String(speedPeriod)+" ms / "+String(1000.0/speedPeriod,1)+" Hz":"Aguardando OBD",12,38066);
 raceText("tRpm",dataSession()&&obdReading&&readings[0].valid&&now-readings[0].at<=1500?String(readings[0].value):"---",3);
 raceText("tThrottle",readings[5].valid&&now-readings[5].at<4000?String(readings[5].value/10.0,0)+"%":"---",4);
 if(false)raceText("tLaunch",ready?"READY":racing.running||racing.rolling?"RUN":"WAIT",5,ready?2016:racing.running||racing.rolling?64512:63488);
 if(false)raceText("tG",fresh?String(racing.gForce,2):"---",6,64512);
 uint32_t clock=racing.lastSplit[RACE_0100];
 if(!clock&&racing.running)clock=now-racing.launchAt;
 if(!clock&&!racing.running)clock=racing.records[RACE_0100].lastMs;
 if(racing.running)raceZeroDisplay=false;
 char displayTime[24];
 raceFormatTime(clock,racing.running||clock!=0,displayTime,sizeof(displayTime));
 if(raceZeroDisplay&&!racing.running)raceFormatTime(0,1,displayTime,sizeof(displayTime));
 raceClock(displayTime);
 raceText("tBest","Melhor "+raceTime(racing.records[RACE_0100].bestMs)+" s",7,65504);
 raceText("tLast","Ultimo "+raceTime(racing.records[RACE_0100].lastMs)+" s",8);
 raceText("t060",raceTime(racing.records[RACE_060].lastMs)+" s",9);
 raceText("t200",raceTime(racing.records[RACE_100200].lastMs)+" s",10);
 raceText("tQuarter",raceTime(racing.records[RACE_QUARTER].lastMs)+" s",11);
 lastRaceDraw=now;
}

void renderSelection(){
 if(replacementMode){
  text("tSelected",SHORT_LABELS[replacementOld],18);
  if(!replacementHeading){indicatorText(12,43,230,28,"Trocar indicador",65535,UI_BG);replacementHeading=true;}
 }else text("tSelected",String(signalCount(selectedSignals))+" / 12",24);
 text("tSelPage",String(selectorPage+1)+" / "+String((SIGNAL_COUNT+7)/8),8);
 for(unsigned row=0;row<8;++row){
  unsigned order=selectorPage*8+row;unsigned index=order<SIGNAL_COUNT?SELECT_ORDER[order]:SIGNAL_COUNT;
  unsigned state=panelSensorState(index,SIGNAL_COUNT,dataSession(),pidKnown,pidAvailable);
  bool used=index<SIGNAL_COUNT&&(selectedSignals&(1UL<<index));
  bool selected=replacementMode?index==replacementChoice:used;
  bool enabled=index<SIGNAL_COUNT&&(replacementMode?
   cardReplacementAllowed(selectedSignals,replacementOld,index,dataSession(),pidKnown,pidAvailable):panelSensorCanToggle(state,selected));
  bool dim=state==PANEL_SENSOR_PENDING||state==PANEL_SENSOR_UNSUPPORTED||(replacementMode&&used&&index!=replacementOld);
  String label=index<SIGNAL_COUNT?String(index)+":"+String(state)+(replacementMode?":R":""):"";
  if(label!=optionLabels[row]){
   String name="tOpt"+String(row);
   String title=index<SIGNAL_COUNT?SHORT_LABELS[index]:"";
   if(replacementMode&&index<SIGNAL_COUNT){if(index==replacementOld)title+=" ATUAL";else if(used)title+=" EM USO";}
   text(name.c_str(),title,24);
   command(name+".pco="+String(dim?25388:65535));
   optionLabels[row]=label;optionChecks[row]=-1;
  }
  int checked=selected?1:0;
  if(optionChecks[row]!=checked){
   const auto &box=CHECK_BOXES[row];
   if(dim){
    command("fill "+String(box.x)+","+String(box.y)+","+String(box.w)+","+String(box.h)+","+String(UI_CARD));
    command("draw "+String(box.x+2)+","+String(box.y+2)+","+String(box.x+box.w-3)+","+String(box.y+box.h-3)+",25388");
    if(checked){
     command("line "+String(box.x+6)+","+String(box.y+box.h/2)+","+String(box.x+box.w/2)+","+String(box.y+box.h-7)+",25388");
     command("line "+String(box.x+box.w/2)+","+String(box.y+box.h-7)+","+String(box.x+box.w-6)+","+String(box.y+6)+",25388");
    }
   }else picture(box.x,box.y,checked?CHECK_ON:CHECK_OFF);
   optionChecks[row]=checked;
  }
  // Pode retirar um item antigo do perfil, mas nao adicionar sensor sem suporte.
  command("tsw hOpt"+String(row)+","+(enabled?"1":"0"));
 }

}


struct DtcUiEntry {uint16_t value;char ecu[12];};
struct DtcUiGroup {DtcUiEntry entries[DTC_LIMIT];unsigned count=0,state=DTC_UNREAD;};
DtcUiGroup dtcGroups[3];
unsigned dtcTab=0,dtcPage=0,dtcSelected=0;
bool dtcBusy=false,dtcMilKnown=false,dtcMilOn=false;
unsigned dtcReported=0;
String dtcStatus="Conecte o OBD2 e toque LER FALHAS.";
FreezeSnapshot frozen={};uint32_t freezeRequest=0;bool freezePainted=false;
unsigned freezePage=0;String freezeStatus="",freezeShown[16];
ObservedFaults observedFaults={};
KilometerRow kilometerRows[KM_MAX_ROWS]={};unsigned kilometerCount=0,kilometerPage=0,kilometerState=KM_UNREAD;
uint32_t kilometerRequest=0;bool kilometerPainted=false,kilometerPartial=false,kilometerSimulated=false;
String kilometerShown[14],kilometerStatus="";
String freezeObservedDate(){
 if(frozen.simulated)return "Simulada / modo teste";
 const auto &g=dtcGroups[dtcTab];if(dtcSelected>=g.count)return "Sem registro da sessao";
 const auto *row=observedFind(&observedFaults,g.entries[dtcSelected].value,g.entries[dtcSelected].ecu);
 if(!row||!row->dated)return "Data nao confirmada";
 FleetDate d=fleetDate(row->day);char b[20];snprintf(b,sizeof(b),"%02u/%02u/%04u",d.day,d.month,d.year);return b;
}
void resetFreezePaint(){freezePainted=false;for(auto &v:freezeShown)v="\x01";}
void invalidateFreeze(){
 if(freezeBusy)obd.cancelDiagnostics();
 ++freezeRequest;if(!freezeRequest)++freezeRequest;
 freezeReset(&frozen,freezeRequest,0,0,0);freezeBusy=false;freezeOpen=false;freezePainted=false;
}

const char *dtcKinds[]={"CONFIRMADOS","PENDENTES","PERMANENTES"};
const char *dtcStateLabel(unsigned state){
 switch(state){
 case DTC_READING:return "Consultando...";
 case DTC_OK:return "Consulta concluida";
 case DTC_NO_RESPONSE:return "Sem resposta para este servico";
 case DTC_UNSUPPORTED:return "Servico nao suportado";
 case DTC_ERROR:return "Falha de comunicacao / formato";
 case DTC_CANCELLED:return "Consulta cancelada";
 case DTC_PARTIAL:return "Resultado parcial / limitado";
 default:return "Ainda nao consultado";
 }
}
String dtcBuiltinDescription(uint16_t code){
 if(code>=0x0301&&code<=0x0308)return "Falha de combustao no cilindro "+String(code-0x0300);
 switch(code){
 case 0x0100:return "Circuito do sensor de fluxo de ar (MAF)";
 case 0x0115:return "Circuito da temperatura do motor";
 case 0x0120:return "Circuito de posicao da borboleta/pedal";
 case 0x0128:return "Motor abaixo da temperatura de regulagem";
 case 0x0130:return "Circuito da sonda de oxigenio";
 case 0x0133:return "Resposta lenta da sonda de oxigenio";
 case 0x0171:return "Mistura pobre - banco 1";
 case 0x0172:return "Mistura rica - banco 1";
 case 0x0300:return "Falhas de combustao aleatorias/multiplas";
 case 0x0335:return "Circuito do sensor de rotacao";
 case 0x0340:return "Circuito do sensor de fase";
 case 0x0420:return "Eficiencia do catalisador - banco 1";
 case 0x0442:return "Pequeno vazamento no sistema EVAP";
 case 0x0500:return "Sensor de velocidade do veiculo";
 case 0x0562:return "Tensao do sistema baixa";
 default:return "Consulte a definicao no manual do veiculo.";
 }
}
String dtcDescription(uint16_t code){DtcDb::Result result;bool complete=DtcLibrary::lookup(code,false,result);if(complete&&result.status==DtcDb::Found)return (result.scope?"["+String(DtcLibrary::scopeName(result.scope))+"] ":String(""))+result.text;String built=dtcBuiltinDescription(code);if(!built.startsWith("Consulte"))return built;if(!complete)return "Consultando biblioteca no cartao...";if(result.status==DtcDb::NotFound)return "Sem definicao; consulte a marca/ECU na Base DTC.";return "Biblioteca indisponivel; consulte a Base DTC.";}

void renderDtc(){
 if(activePage==13){
  text("tStatus",dtcStatus,56);
  text("tMil",dtcMilKnown?(dtcMilOn?"MIL: LIGADA":"MIL: APAGADA"):"MIL: ---",16);
  command(String("tMil.pco=")+(dtcMilKnown?(dtcMilOn?"64512":"2016"):"38066"));
  String totals;
  for(unsigned i=0;i<3;++i){
   if(i)totals+="   ";totals+=i==0?"C: ":i==1?"P: ":"PR: ";
   totals+=(dtcGroups[i].state==DTC_OK||dtcGroups[i].state==DTC_PARTIAL)?String(dtcGroups[i].count):"--";
  }
  text("tTotals",totals,36);
  const auto &g=dtcGroups[dtcTab];unsigned pages=max(1U,(g.count+2)/3);if(dtcPage>=pages)dtcPage=pages-1;
  text("tPager",String(dtcKinds[dtcTab])+" "+String(dtcPage+1)+"/"+String(pages)+" | "+dtcStateLabel(g.state),56);
  text("tRun",dtcBusy?"CANCELAR":"LER FALHAS",12);
  command(String("tRun.pco=")+(dtcBusy?"63488":"2016"));
  for(unsigned i=0;i<3;++i){
   unsigned index=dtcPage*3+i;char name[16],code[6];bool exists=index<g.count;
   if(exists)dtcFormat(g.entries[index].value,code);
   snprintf(name,sizeof(name),"tCode%u",i);text(name,exists?code:"---",6);
   snprintf(name,sizeof(name),"tDesc%u",i);text(name,exists?dtcDescription(g.entries[index].value):(i==0&&g.state==DTC_OK?"Nenhum codigo retornado nesta categoria.":""),44);
   snprintf(name,sizeof(name),"tEcu%u",i);text(name,exists?String("ECU: ")+g.entries[index].ecu:"",38);
   command("tsw hCode"+String(i)+","+(exists?"1":"0"));
  }
  for(unsigned i=0;i<3;++i)command("draw "+String(8+i*158)+",108,"+String(155+i*158)+",135,"+String(i==dtcTab?2016:64512));
 }else if(activePage==14){
  const auto &g=dtcGroups[dtcTab];if(dtcSelected>=g.count)return;
  auto &e=g.entries[dtcSelected];char code[6];dtcFormat(e.value,code);
  text("tStatus",String(dtcKinds[dtcTab])+" / resultado da ultima consulta",56);
  text("tCode",code,6);String description=dtcDescription(e.value);
  text("tDesc1",description.substring(0,54),54);text("tDesc2",description.length()>54?description.substring(54):"",54);
  text("tOrigin",String("ECU: ")+e.ecu+" | "+("PCBU"[(e.value>>14)&3]=='P'?"Motor / transmissao":"Consulte a montadora"),54);
 }
}


void designHeader(){
 String value=demoActive?"MODO TESTE":pairing?"Pareando":linkUp?(obdReading?"OBD conectado":busy?"Iniciando OBD":"OBD sem leitura"):"OBD desconectado";
 uint16_t color=demoActive?64512:pairing?38066:linkUp?(obdReading?2016:64512):38066;
 String key=value+String(color);
 if(key!=designHeaderShown){picture(299,10,HEADER_FIRST+(demoActive?2:pairing?3:linkUp?(obdReading?1:2):0));text("tConn",value,24);command("tConn.pco="+String(color));designHeaderShown=key;}
}
void designArc(unsigned index){
 if(activePage!=3)return;
 unsigned level=index==0&&readings[index].valid?min(32U,(unsigned)max(0L,(long)readings[index].value)/250U):0;
 if((int)level==arcShown)return;
 for(unsigned i=0;i<32;++i){
  if(arcShown>=0&&((unsigned)arcShown>i)==(level>i))continue;
  picture(ARC_POS[i][0],ARC_POS[i][1],level>i?ARC_ON[i]:ARC_OFF[i]);
 }arcShown=level;
}
void renderConfigDesign(){
 if(cfgShownMode!=cfgMode){
  const char *names[2]={"tClassic","tBle"};unsigned xs[2]={244,12};
  for(unsigned i=0;i<2;++i){bool on=cfgMode==(int)i;uint16_t fill=on?themeAccent():UI_CARD;
   command("fill "+String(xs[i]+1)+",81,224,35,"+String(fill));
   command(String(names[i])+".bco="+String(fill));command(String(names[i])+".pco="+String(on?UI_BG:65535));
   text(names[i],i?"BLE":"Classico",16);
  }cfgShownMode=cfgMode;
 }
 static const char *pins[3]={"1234","0000","123456"};
 if(cfgShownPin!=cfgPin){
  for(unsigned i=0;i<3;++i){bool on=cfgPin==pins[i];unsigned x=22+i*148;uint16_t fill=on?themeAccent():UI_CARD;
   command("fill "+String(x+1)+",158,136,31,"+String(fill));
   String name="tPin"+String(i);command(name+".bco="+String(fill));command(name+".pco="+String(on?UI_BG:65535));text(name.c_str(),pins[i],8);
  }cfgShownPin=cfgPin;
 }
 if(cfgShownSSP!=(int)cfgSSP){picture(392,210,TOGGLE_FIRST+(cfgSSP?1:0));cfgShownSSP=cfgSSP;}
 if(cfgInfoShown!=statusText){text("tInfo",statusText,55);cfgInfoShown=statusText;}
}
void renderConnectionDesign(){
 text("tPeer",demoActive?"Conexao simulada / sem veiculo":linkUp?peerName:statusText,32);
 text("tCount",String(deviceCount)+" / pagina "+String(offset/4+1),20);
 text("tSearch",dataSession()?"Desconectar":busy?"Cancelar":"Buscar",14);
 text("tConnect",dataSession()?"Painel":"Conectar",12);
 for(int row=0;row<4;++row){
  int index=offset+row;unsigned y=78+row*45;bool exists=index<deviceCount,chosen=exists&&selected==index;
  command("draw 10,"+String(y)+",469,"+String(y+39)+","+String(chosen?themeAccent():UI_LINE));
  command("cirs 26,"+String(y+18)+",5,"+String(chosen?themeAccent():UI_CARD));
  String n="tN"+String(row),m="tM"+String(row);
  text(n.c_str(),exists?devices[index].name:"---",32);
  String detail=exists?String(radioMode==LOW_ENERGY?"BLE":"SPP")+" / "+devices[index].rssi+" dBm":"";
  text(m.c_str(),detail,34);
 }
}
void dtcText(const char *name,const String &value,unsigned slot,uint16_t color=65535){
 String key=value+":"+String(color);if(slot>=24||dtcShown[slot]==key)return;
 text(name,value,slot>=9?41:54);command(String(name)+".pco="+String(color));dtcShown[slot]=key;
}
void renderDtcDesign(){
 if(activePage==14){
  const auto &g=dtcGroups[dtcTab];if(dtcSelected>=g.count)return;
  const auto &e=g.entries[dtcSelected];char code[6];dtcFormat(e.value,code);
  dtcText("tCode",code,0);String description=dtcDescription(e.value);
  int cut=description.length()>51?description.lastIndexOf(' ',51):description.length();if(cut<1)cut=51;
  dtcText("tDesc1",description.substring(0,cut),1);
  dtcText("tDesc2",description.length()>(unsigned)cut?description.substring(cut+1):"",2);
  dtcText("tOrigin",String("ECU ")+e.ecu+" / "+(DtcLibrary::scope()?String(DtcLibrary::scopeName(DtcLibrary::scope()))+" (referencia)":String("Padrao SAE")),3);
  if(dtcShown[4]=="\x01"){indicatorText(12,235,456,33,"Freeze Frame / dados da falha",UI_BG,themeAccent());dtcShown[4]="drawn";}if(dtcShown[5]=="\x01"){indicatorText(188,48,280,29,"Ver na biblioteca",65535,UI_CARD);dtcShown[5]="drawn";}return;
 }
 const auto &g=dtcGroups[dtcTab];unsigned pages=max(1U,(g.count+2)/3);if(dtcPage>=pages)dtcPage=pages-1;
 dtcText("tStatus",dtcBusy?dtcStatus:dtcStatus.length()?dtcStatus:dtcStateLabel(g.state),0,38066);
 dtcText("tMil",dtcMilKnown?(dtcMilOn?"Luz de injecao: ligada":"Luz de injecao: apagada"):"Luz de injecao: ---",1,dtcMilKnown?(dtcMilOn?64512:2016):38066);
 dtcText("tPager",String(dtcPage+1)+"/"+String(pages),2,38066);
 dtcText("tRun",dtcBusy?"Cancelar":"Ler falhas",3,UI_BG);
 if(dtcShown[4]=="\x01"){
  command("fill 12,45,190,29,"+String(UI_BG));indicatorText(12,45,60,29,"Apagar",UI_BG,themeAccent());indicatorText(78,45,40,29,"KM",UI_BG,themeAccent());indicatorText(124,45,78,29,"Base DTC",UI_BG,themeAccent());dtcShown[4]="drawn";
 }
 if(dtcTabShown!=(int)dtcTab){
  static const char *tabs[3]={"Confirmados","Pendentes","Permanentes"};
  for(unsigned i=0;i<3;++i){unsigned x=12+i*154;uint16_t fill=i==dtcTab?themeAccent():UI_CARD;
   command("fill "+String(x+1)+",83,146,31,"+String(fill));
   String name="tTab"+String(i);command(name+".bco="+String(fill));command(name+".pco="+String(i==dtcTab?UI_BG:65535));text(name.c_str(),tabs[i],18);
  }dtcTabShown=dtcTab;
 }
 for(unsigned i=0;i<3;++i){unsigned ix=dtcPage*3+i;char code[6]={};bool exists=ix<g.count;if(exists)dtcFormat(g.entries[ix].value,code);
  String name="tCode"+String(i);dtcText(name.c_str(),exists?code:"---",9+i);
  name="tDesc"+String(i);dtcText(name.c_str(),exists?dtcDescription(g.entries[ix].value):(i==0&&g.state==DTC_OK?"Nenhum codigo retornado":""),12+i);
  String enable=exists?"1":"0";if(dtcShown[15+i]!=enable){command("tsw hCode"+String(i)+","+enable);dtcShown[15+i]=enable;}
 }
}
void renderLoading(){
 if(bootReconnect.painted)return;
 command("tsw 255,0");command("vis 255,0");command("fill 0,0,480,320,"+String(UI_BG));
 indicatorText(20,35,440,42,"EPROJECTS DRIVE",themeAccent(),UI_BG);
 indicatorText(20,116,440,36,"Conectando ao seu OBD2...",65535,UI_BG);
 indicatorText(20,161,440,28,"Reconexao automatica",38066,UI_BG);
 command("fill 100,222,280,5,"+String(themeAccent()));bootReconnect.painted=1;
}
void renderDtcModal(){
 if(dtcModalPainted)return;
 command("tsw 255,0");command("vis 255,0");command("fill 0,0,480,320,"+String(UI_BG));
 indicatorText(15,20,450,35,"APAGAR FALHAS",themeAccent(),UI_BG);
 indicatorText(15,67,450,26,"Ignicao ligada / motor desligado",65535,UI_BG);
 indicatorText(15,101,450,24,"Apaga DTCs e dados congelados.",65535,UI_BG);
 indicatorText(15,130,450,24,"Reinicia monitores de emissao.",64512,UI_BG);
 indicatorText(15,158,450,24,"Nao corrige a causa do defeito.",38066,UI_BG);
 indicatorText(15,184,450,24,"Permanentes dependem da propria ECU.",38066,UI_BG);
 indicatorText(20,220,210,44,"Cancelar",65535,UI_CARD);
 indicatorText(250,220,210,44,"Confirmar",UI_BG,themeAccent());dtcModalPainted=true;
}
void diagnosticTap(int x,int y){
 if(activePage!=13||!uiAction(&uiSession,uiSession.token))return;
 if(kilometerOpen){kilometerTap(x,y);return;}
 if(!dtcClearModal&&x>=124&&x<202&&y>=45&&y<74){DtcLibraryUi::open();return;}
 if(!dtcClearModal&&x>=78&&x<118&&y>=45&&y<74){kilometerOpen=true;startKilometers();dirty=true;return;}
 if(!dtcClearModal){if(!dtcBusy&&x>=12&&x<72&&y>=45&&y<74){dtcClearModal=true;dtcModalPainted=false;dirty=true;}return;}
 if(y<220||y>=264)return;
 if(x>=20&&x<230){navigate("diagnostico",13);return;}
 if(x<250||x>=460||dtcBusy)return;
 if(demoActive){for(unsigned i=0;i<2;++i){dtcGroups[i].count=0;dtcGroups[i].state=DTC_OK;}dtcMilOn=false;dtcMilKnown=true;dtcStatus="SIMULACAO: falhas apagadas apenas no teste.";navigate("diagnostico",13);return;}
 if(!linkUp||busy){dtcStatus="Conecte o OBD2 e aguarde a leitura.";navigate("diagnostico",13);return;}
 autoStartAt=0;obd.prepareStart();obd.prepareDiagnostics();dtcBusy=true;dtcStatus="Verificando condicoes para apagar...";
 enqueue(CLEAR_DTC);navigate("diagnostico",13);
}

#include "FreezeUi.h"
#include "OdometerUi.h"
#include "DriveFeatures.h"
#include "ExperienceUi.h"
#include "FleetUi.h"
#include "DemoMode.h"
#include "RecorderUi.h"
#include "DtcLibraryUi.h"

void openReplacement(int x,int y){
 if(!panelVisible()||indicatorOpen||replacementMode||!dataSession())return;
 int slot=indicatorCardAt(activePage,x,y);if(slot<0)return;
 unsigned ids[SIGNAL_COUNT],n=selectedList(ids),at=panelPage*6+(unsigned)slot;
 if(at>=n)return;
 replacementOld=replacementChoice=ids[at];replacementMask=selectedSignals;replacementProfile=activeProfile;
 if(selectionSaveAt)persistSelection();
 replacementMode=true;replacementAwaitPress=true;selectionReturnPage=activePage;selectorPage=0;
 for(unsigned i=0;i<SIGNAL_COUNT;++i)if(SELECT_ORDER[i]==replacementOld){selectorPage=i/8;break;}
 navigate("sensores",9);
}

void radioWorker(void *) {
  bootMemory("antes do radio");
  obd.begin(events);
  radioOK=initializeRadio();
  bootMemory(radioOK?"radio pronto":"radio falhou");if(!radioOK)radioBootDone=true;
  post(EV_STATUS,radioOK ? "Pronto. Toque BUSCAR para listar aparelhos." : "Falha ao iniciar o radio Bluetooth");
  if(!radioOK)post(CONNECT_FAILED,"Radio indisponivel");
  if(radioOK){Job first={};first.type=SCAN;
   if(preferences.getBool("bt_auto",true)){
    String mac=preferences.getString("lastmac","");
    if(mac.length()==17){
     first.type=CONNECT;first.automatic=true;mac.toCharArray(first.device.mac,sizeof(first.device.mac));
     preferences.getString("lastname","OBD").toCharArray(first.device.name,sizeof(first.device.name));
     first.device.addrType=preferences.getUChar("lasttype",0);
    }
    preferences.putBool("resume_bt",false);
   }
   busy=true;xQueueSend(jobs,&first,0);}
  bool wasConnected=false;bool firstJob=true;Device recoveryPeer={};
  for(;;) {
    if(demoActive||demoRequested){
     autoStartAt=0;obd.requestStop();
     if(obd.isRunning())obd.stop("Leitura real parada para o Modo Teste.");
     bool physical=radioOK&&(radioMode==CLASSIC?SerialBT.connected(0):bleClient&&bleClient->isConnected());
     if(physical){if(radioMode==CLASSIC)SerialBT.disconnect();else bleClient->disconnect();}
     if(physical||wasConnected){obd.linkDown();post(LINK_DOWN,"Conexao real encerrada para o teste.");}
     wasConnected=false;Job discarded;while(xQueueReceive(jobs,&discarded,0)==pdTRUE){}
     disconnectRequested=false;busy=false;pairing=false;
     bool stillConnected=radioOK&&(radioMode==CLASSIC?SerialBT.connected(0):bleClient&&bleClient->isConnected());
     radioQuiescent=!stillConnected;radioBootDone=true;
     vTaskDelay(pdMS_TO_TICKS(10));continue;
    }
    radioQuiescent=false;
    Job job;
    if(xQueueReceive(jobs,&job,pdMS_TO_TICKS(obd.isRunning()?2:80))==pdTRUE) {
      if(!radioOK) {post(EV_STATUS,"Radio indisponivel; reinicie o sistema");busy=false;continue;}
      if(job.type==SCAN) {
        bool connected=radioMode==CLASSIC ? SerialBT.connected(0) : bleClient->isConnected();
        if(connected) {post(EV_STATUS,"Desconecte antes de iniciar nova busca");busy=false;radioBootDone=true;continue;}
        post(EV_STATUS,"Buscando aparelhos por 10 segundos...");
        if(radioMode==CLASSIC) {
          // Reinicia SPP apos uma conexao: evita o cache de descoberta da biblioteca.
          if(!firstJob){
           SerialBT.end(); vTaskDelay(pdMS_TO_TICKS(150));
           if(useSSP) SerialBT.enableSSP(true,true); else SerialBT.disableSSP();
           radioOK=SerialBT.begin(LOCAL_BT_NAME,true,true);
           if(!useSSP) SerialBT.setPin(pinCode,strlen(pinCode));
          }
          SerialBT.discoverClear();
          bool ok=radioOK && SerialBT.discoverAsync([](BTAdvertisedDevice *d){
            Device result={};
            snprintf(result.name,sizeof(result.name),"%s",d->haveName() ? d->getName().c_str() : "Bluetooth sem nome");
            snprintf(result.mac,sizeof(result.mac),"%s",d->getAddress().toString().c_str());
            result.rssi=d->getRSSI(); post(FOUND,"",0,&result);
          },SCAN_MS);
          uint32_t start=millis();
          if(ok) while(millis()-start<SCAN_MS && !cancelJob.load()) vTaskDelay(pdMS_TO_TICKS(40));
          if(ok) SerialBT.discoverAsyncStop();
          if(!ok) post(EV_STATUS,"Nao foi possivel iniciar a busca classica");
        } else {
          BLEDevice::getScan()->clearResults();
          // Busca sincrona ocorre so na tarefa do radio; a tela continua responsiva.
          BLEDevice::getScan()->start(SCAN_MS/1000,false);
        }
        post(SCAN_END,cancelJob ? "Busca cancelada" : "Busca concluida. Selecione um aparelho.");
      } else if(job.type==CONNECT) {
        if(job.automatic&&cancelJob.load()){post(CONNECT_FAILED,"Reconexao automatica expirou. Toque BUSCAR.");busy=false;firstJob=false;radioBootDone=true;continue;}
        recoveryPeer=job.device;obd.selectPeer(job.device.mac);
        bootMemory("antes conectar");
        post(EV_STATUS,"Conectando... aguarde o pareamento.");
        bool ok=false;
        if(radioMode==CLASSIC) {
          SerialBT.setTimeout(CONNECT_TIMEOUT_MS);
          ok=SerialBT.connect(BTAddress(String(job.device.mac)));
        } else {
          ok=bleClient->connect(BLEAddress(String(job.device.mac)),job.device.addrType,job.automatic?5000:CONNECT_TIMEOUT_MS);
        }
        bootMemory(ok?"conexao pronta":"conexao falhou");
        if((cancelJob.load()||disconnectRequested.load()||demoActive.load()||demoRequested.load()) && ok) {
          if(radioMode==CLASSIC) SerialBT.disconnect(); else bleClient->disconnect();
          ok=false;
        }
        if(ok) {post(LINK_UP,"Conectado",0,&job.device);wasConnected=true;autoStartAt=millis()+900;}
        else {
         post(CONNECT_FAILED,"Falhou. Confira modo, PIN e servico do aparelho.");
         if(firstJob&&!cancelJob.load()){Job scan={};scan.type=SCAN;xQueueSend(jobs,&scan,0);}
        }
        pairing=false;pairReply=-1;
      } else if(job.type==DISCONNECT) {
        obd.stop("Desconectando adaptador...");
        if(radioMode==CLASSIC) SerialBT.disconnect(); else bleClient->disconnect();
        obd.linkDown();
        wasConnected=false;post(LINK_DOWN,"Desconectado");
      } else if(job.type==TEST_OBD) {
        obd.prepareStart();obd.identify();
      } else if(job.type==START_OBD) {
        obd.start();
      } else if(job.type==READ_KILOMETERS) {
        obd.odometer(job);
      } else if(job.type==READ_FREEZE) {
        obd.freezeFrame(job);
      } else if(job.type==CLEAR_DTC) {
        obd.clearFaults();
      } else if(job.type==READ_DTC) {
        obd.diagnose();
      } else if(job.type==STOP_OBD) {
        obd.stop();
      }
      firstJob=false;busy=false;radioBootDone=true;
    }
    bool now=radioOK && (radioMode==CLASSIC ? SerialBT.connected(0) : bleClient->isConnected());
    if(wasConnected && !now) {obd.linkDown();post(LINK_DOWN,"Conexao perdida ou encerrada");}
    if(!wasConnected && now){post(LINK_UP,"Conectado");autoStartAt=millis()+900;}
    wasConnected=now;
    if(disconnectRequested.exchange(false)){
      autoStartAt=0;obd.stop("Desconectando...");
      if(now){if(radioMode==CLASSIC)SerialBT.disconnect();else bleClient->disconnect();}
      obd.linkDown();wasConnected=false;now=false;post(LINK_DOWN,"Desconectado");
    }
    uint32_t when=autoStartAt.load();
    if(when&&now&&!busy&&static_cast<int32_t>(millis()-when)>=0){
      autoStartAt=0;busy=true;obd.prepareStart();obd.start();busy=false;
    }
    obd.tick();
    if(obd.takeReconnectRequest()&&!busy.load()&&!disconnectRequested.load()&&!cancelJob.load()&&!demoActive.load()&&!demoRequested.load()){
      bool idle=false;if(!busy.compare_exchange_strong(idle,true))continue;
      autoStartAt=0;
      if(recoveryPeer.mac[0]){
        // One retry only: the failed batch stays disabled for this peer. A
        // subsequent single-PID failure stops normally without another retry.
        diagnosticLog.write("PERF","Reconexao unica: lote bloqueado para este adaptador.");
        if(radioMode==CLASSIC)SerialBT.disconnect();else if(bleClient)bleClient->disconnect();
        obd.linkDown();wasConnected=false;post(LINK_DOWN,"Recuperando adaptador em modo individual...");
        uint32_t settle=millis();
        while(millis()-settle<1500&&!cancelJob.load()&&!disconnectRequested.load()&&!demoActive.load()&&!demoRequested.load())vTaskDelay(pdMS_TO_TICKS(25));
        if(cancelJob.load()||disconnectRequested.load()||demoActive.load()||demoRequested.load()){busy=false;continue;}
        Job retry={};retry.type=CONNECT;retry.device=recoveryPeer;
        if(xQueueSend(jobs,&retry,0)!=pdTRUE){busy=false;post(EV_STATUS,"Fila ocupada. Reconecte o adaptador pelo menu.");}
      }else {busy=false;post(EV_STATUS,"Lote bloqueado. Reconecte o adaptador pelo menu.");}
    }
  }
}
void enqueue(JobType type,const Device *device) {
  if(demoActive||demoRequested){status("Modo Teste: operacao real bloqueada.");return;}
  bool idle=false;if(!busy.compare_exchange_strong(idle,true)) {status("Operacao em andamento. Aguarde ou cancele.");return;}
  Job job={};job.type=type;if(device)job.device=*device;
  cancelJob=false;
  busy=true;
  if(xQueueSend(jobs,&job,0)!=pdTRUE) {busy=false;status("Fila ocupada. Tente novamente.");}
}
void render() {
 if(hmiV12&&!uiCanDraw(&uiSession))return;
 if(hmiV12&&DtcLibraryUi::opened()){DtcLibraryUi::render();dirty=false;lastRender=millis();return;}
 if(hmiLegacyDesign&&activePage==18){text("tInfo","Instale DRIVE 1.1.3. Atualizacao continua disponivel.",60);dirty=false;lastRender=millis();return;}
 if(!hmiV12&&activePage!=0&&activePage!=1&&activePage!=12&&activePage!=15){
  text(activePage==11?"tMenuStatus":activePage==9?"tHint":activePage==10?"tLog":"tStatus","Instale a interface DRIVE 1.1.3 pelo menu Atualizar.",56);
  dirty=false;lastRender=millis();return;
 }
 if(hmiV12&&themeSent!=(int)themeIndex()){navigate(UI_PAGES[activePage],activePage);return;}
 if(hmiV12&&activePage==0&&bootReconnect.active){renderLoading();dirty=false;lastRender=millis();return;}
 if(hmiV12&&recordingUiOpen){recordingRender();dirty=recordingNeedsFrame();lastRender=millis();return;}
 if(hmiV12&&activePage==13&&kilometerOpen){renderKilometers();dirty=false;lastRender=millis();return;}
 if(hmiV12&&activePage==14&&freezeOpen){renderFreeze();dirty=false;lastRender=millis();return;}
 if(hmiV12&&activePage==13&&dtcClearModal){renderDtcModal();dirty=false;lastRender=millis();return;}
 if(hmiV12){designHeader();renderExperienceHeader();if(!panelVisible())recordingRenderHeader();}
 if(hmiV12&&activePage>=33){renderFleet();dirty=false;lastRender=millis();return;}
 if(hmiV12&&activePage>=26){renderExperience();dirty=false;lastRender=millis();return;}
 if(hmiV12&&activePage>=20&&activePage<=25){renderDrive();dirty=false;lastRender=millis();return;}
 if(hmiV12&&activePage==0){renderConnectionDesign();dirty=false;lastRender=millis();return;}
 if(hmiV12&&activePage==1){renderConfigDesign();dirty=false;lastRender=millis();return;}
 if(hmiV12&&activePage==18){
  text("tRead",obdReading?"Ativa":"Pausada",12);command(String("tRead.pco=")+(obdReading?"2016":"38066"));
  dirty=false;lastRender=millis();return;
 }
 if(activePage==16||activePage==17){renderRacing();}
 else if(activePage==2){text("tPass",pairCode,6);text("tPair",pairTitle,40);}
 else if(activePage==15){
  String masked;for(unsigned i=0;i<updateAccess.used;++i)masked+="*";
  text("tKey",masked,8);
  text("tAuth",updateLocked(&updateAccess,millis())?String("Aguarde ")+updateRemaining(&updateAccess,millis())+"s para tentar.":authMessage,56);
  authRenderAt=millis();
 }else if(activePage==13||activePage==14){if(hmiV12)renderDtcDesign();else renderDtc();}
 else if(activePage==0){
  text("tStatus",statusText,56);
  text("tPeer",linkUp?peerName:String("Modo: ")+(radioMode==CLASSIC?"CLASSICO / SPP":"BLE / GATT"),50);
  text("tSearch",linkUp?"DESCONECTAR":busy?"CANCELAR":"BUSCAR",12);
  text("tConnect",linkUp?"PAINEL":"CONECTAR",12);
  text("tCount",String(deviceCount)+" encontrados / lista "+String(offset/4+1),38);
  for(int row=0;row<VISIBLE_ROWS;++row){
   int index=offset+row;String name=index<deviceCount?String(devices[index].name):"---";
   String detail=index<deviceCount?String(devices[index].mac)+"  "+String(devices[index].rssi)+" dBm":"";
   String n="tN"+String(row),m="tM"+String(row);text(n.c_str(),name,32);text(m.c_str(),detail,34);
   command(n+".pco="+String(index==selected?2016:65535));command(m+".pco="+String(index==selected?2016:33840));
  }
 }else if(activePage==1){
  text("tCfg",radioMode==CLASSIC?"CLASSICO / SPP":"BLE / GATT",26);
  text("tPin",String("PIN: ")+pinCode+(useSSP?" / SSP ligado":" / PIN legado"),36);text("tInfo",statusText,55);
 }else if(panelVisible()){if(indicatorOpen)renderIndicator();else {renderPanel();recordingRenderHeader();}}
 else if(activePage==9)renderSelection();
 else if(activePage==10){
  char lines[8][64];uint32_t actualEnd=0;
  diagnosticLog.snapshot(logLive?0:logEnd,lines,actualEnd,logFirst,logLast);logEnd=actualEnd;
  String head=logLive?"AO VIVO":"PAUSADO";
  String metric=obdReading?"Leitura continua ativa":"Leitura parada";
  if(head!=shownLogHeader){text("tLog",head,56);shownLogHeader=head;}
  if(metric!=shownMetric){text("tMetric",metric,28);shownMetric=metric;}
  for(unsigned row=0;row<8;++row){
   String line=lines[row];
   if(line!=shownLogs[row]){
    String name="tL"+String(row);text(name.c_str(),line,56);
    unsigned col=line.indexOf("ERRO")>=0?63488:line.indexOf("RX")>=0?2016:line.indexOf("TX")>=0?64512:line.indexOf("BLE")>=0?2047:65535;
    command(name+".pco="+String(col));shownLogs[row]=line;
   }
  }
  text("tPause",logLive?"Pausar visual":"Ao vivo",16);
  logRevision=diagnosticLog.revision();logRenderAt=millis();
 }else if(activePage==11)text("tMenuStatus",obdStatus,56);
 dirty=false;lastRender=millis();
}

void finishWifiHandoff(){
 if(selectionSaveAt)persistSelection();pauseAlerts();saveAlertHistory();saveFleet();saveExperience();saveProfiles();saveTrips();preferences.putBool("resume_bt",true);if(raceSavedRevision!=racing.revision)saveRacing();
 uiOutput.clear();if(!enterSdUpdater(Hmi)){status("Instalacao inicial Wi-Fi requer pacote completo por USB.");text("tWifi","Buscar atualizacoes",30);dirty=true;}
}
void serviceWifiHandoff(){if(!wifiHandoffPending)return;if(uiSession.target!=12){wifiHandoffPending=false;return;}int state=Recorder::prepareUpdate();if(state>0){wifiHandoffPending=false;finishWifiHandoff();}else if(state<0||millis()-wifiHandoffAt>=6000){wifiHandoffPending=false;text("tWifi","Buscar atualizacoes",30);status("Gravacao nao finalizada. Aguarde e tente novamente.");}}
void handle(String line) {
 if(line.startsWith("HMI:")){int end=line.indexOf(':',4);String version=line.substring(4,end>4?end:line.length());unsigned code=version.toInt();if(code>=1000&&code<10000)pcUiObserved=String(code/1000)+"."+String((code/100)%10)+"."+String(code%100);else pcUiObserved=version;
  if(line=="HMI:3003:"+String(UI_SIGNATURE)||line=="HMI:3002:142362084"||line=="HMI:3001:142362083"||line=="HMI:3000:142362082"||line=="HMI:2100:142362081"||line=="HMI:2000:142362080"||line=="HMI:1103:1057418162"){hmiV9=hmiV10=hmiV12=true;hmiLegacyDesign=false;uiSession.compatible=1;return;}
  hmiV12=false;uiSession.compatible=0;
  if(line.startsWith("HMI:1100:")||line.startsWith("HMI:1014:")||line.startsWith("HMI:1011:")||line.startsWith("HMI:1012:")||line.startsWith("HMI:1013:")){hmiV9=hmiV10=hmiLegacyDesign=true;uiSession.compatible=1;}
  else if(line=="HMI:12"||line=="HMI:1010"){hmiV9=hmiV10=hmiLegacyDesign=true;}
  return;
 }
 if(line.startsWith("READY:")){
  int sep=line.indexOf(':',6);if(sep<0)return;
  String ps=line.substring(6,sep),ts=line.substring(sep+1);int page=ps.toInt();uint32_t token=strtoul(ts.c_str(),nullptr,10);
  if(ps!=String(page)||ts!=String(token))return;
  if(page==0&&token==0&&uiSession.token){uiSession.permit=0;connectionExplicit=false;navigate("bluetooth",0);return;}
  if(uiConfirm(&uiSession,page,token)){activePage=page;resetUi();if(page==12)wire("tWifi.txt=\"Buscar atualizacoes\"");if(replacementMode&&page==9)wire("sendxy=1");if(page==13||page==14||recordingTouchPage())wire("sendxy=1");recordingHeader="";dirty=true;}
  return;
 }
 if(line.startsWith("PAGE:")){
  if(hmiV12||!hmiLegacyDesign)return;
  String ps=line.substring(5);int page=ps.toInt();
  if(ps==String(page)&&uiSession.waiting&&page==uiSession.target){uiSession.waiting=0;uiSession.active=activePage=page;resetUi();if(page==12)wire("tWifi.txt=\"Buscar atualizacoes\"");dirty=true;}
  else if(!uiSession.waiting&&page!=activePage)navigate("bluetooth",0);
  return;
 }
 if(line.startsWith("DO:")){
  int sep=line.indexOf(':',3);if(sep<0)return;
  String ts=line.substring(3,sep);uint32_t token=strtoul(ts.c_str(),nullptr,10);
  if(ts!=String(token)||!uiAction(&uiSession,token))return;
  line=line.substring(sep+1);
 }else if(hmiV12)return; // A IHM atual sempre identifica a origem do toque.
 if(recordingUiOpen)return;
 if(kilometerOpen)return;
 if(freezeOpen)return;
 if(dtcClearModal)return;
 if(bootReconnect.active)return;
 if(replacementMode&&replacementAwaitPress)return;
 if(uiSession.waiting)return;
 if(line=="OBD:STOP"||(line=="OBD:TOGGLE"&&(obdReading||busy||autoStartAt.load()))||line=="DISCONNECT"||line=="CANCEL"||(line=="SCAN"&&(linkUp||busy))){alertManualPause=true;pauseAlerts();}
 if(line=="OBD:START"||(line=="OBD:TOGGLE"&&!obdReading&&!busy&&!autoStartAt.load())){alertManualPause=false;alertLastDataAt=millis();alertExpected=false;}
 if(handleFleet(line))return;
 if(handleExperience(line))return;
 if(line.startsWith("NAV:")){
  String ps=line.substring(4);int id=ps.toInt();if(ps==String(id)&&id>=0&&id<40){if(id==11&&demoRequested){statusText="Aguarde a ativacao do teste.";dirty=true;return;}if(id==0&&demoActive)stopDemo();navigate(UI_PAGES[id],id);}return;
 }
 if(line=="UI:SETTINGSBACK"){navigate(UI_PAGES[dataSession()?settingsReturn:0],dataSession()?settingsReturn:0);return;}
 if(handleDemo(line))return;

 if(line.startsWith("TOUCH:")){
  if(!hmiV12||!panelVisible())return;
  int sep=line.indexOf(':',6);if(sep<0)return;
  String xs=line.substring(6,sep),ys=line.substring(sep+1);int x=xs.toInt(),y=ys.toInt();
  if(xs==String(x)&&ys==String(y))gestureDrag(&touchGesture,x,y,millis());
  return;
 }
 if(handleDrive(line))return;
 if(line=="UI:SETTINGS"){if(activePage!=18&&activePage!=20&&activePage!=25&&activePage!=1)settingsReturn=activePage==0?0:11;if(hmiV12||hmiLegacyDesign)navigate("ajustes",18);else navigate("config",1);return;}
 if(line=="UI:BTCONFIG"){
  // Durante a sessao, Ajustes > Bluetooth abre a conexao explicitamente.
  if(dataSession()&&activePage==18){connectionExplicit=true;navigate("bluetooth",0);return;}
  cfgMode=radioMode==LOW_ENERGY?1:0;cfgPin=pinCode;cfgSSP=useSSP;cfgEditing=true;
  statusText="Desconecte para alterar.";navigate("config",1);return;
 }
 if(line.startsWith("CFG:")){
  if(activePage!=1||!hmiV12)return;
  if(line=="CFG:MODE:0"||line=="CFG:MODE:1")cfgMode=line.endsWith("1")?1:0;
  else if(line.startsWith("CFG:PIN:")){
   String value=line.substring(8);if(value=="1234"||value=="0000"||value=="123456")cfgPin=value;
  }else if(line=="CFG:SSP")cfgSSP=!cfgSSP;
  else if(line=="CFG:SAVE"){
   if(busy||linkUp){statusText="Desconecte e aguarde antes de salvar.";dirty=true;return;}
   bool reboot=cfgMode!=(radioMode==LOW_ENERGY?1:0)||cfgSSP!=useSSP;
   preferences.putUChar("mode",cfgMode);preferences.putBool("ssp",cfgSSP);preferences.putString("pin",cfgPin);
   cfgPin.toCharArray(pinCode,sizeof(pinCode));pinNumber=cfgPin.toInt();
   if(reboot){status("Ajustes salvos. Reiniciando...");restartAt=millis()+700;}
   else{
    if(radioMode==CLASSIC)SerialBT.setPin(pinCode,strlen(pinCode));else BLESecurity::setPassKey(true,pinNumber.load());
    status("Ajustes salvos.");
   }
  }
  dirty=true;return;
 }
 if(line=="UI:MONITOR"){logReturnPage=activePage;navigate("monitor",10);return;}
 if(line=="UI:LOGRETURN"){
  if(logReturnPage==16&&racing.enabled)navigate("racing",16);
  else if(logReturnPage==14)navigate("falha",14);
  else if(logReturnPage==13)navigate("diagnostico",13);
  else navigate("menu",11);
  return;
 }
 if(line=="SENS:BACK"){if(selectionReturnPage==18)navigate("ajustes",18);else if(selectionReturnPage==21)navigate("perfis",21);else showPanel();return;}
 if(line=="SENS:APPLY"&&replacementMode){
  if(!dataSession()||selectedSignals!=replacementMask||activeProfile!=replacementProfile){replacementMode=false;showPanel();return;}
  if(replacementChoice==replacementOld){replacementMode=false;showPanel();return;}
  uint32_t next=selectedSignals;
  if(!cardReplace(&currentExperience(),&next,replacementOld,replacementChoice,dataSession(),pidKnown,pidAvailable)){
   text("tSelected","Sem suporte",18);return;
  }
  selectedSignals=next;if(profileSetSignals(&profileStore,activeProfile,next))profilesDirty=true;
  obd.setSelection(next);saveExperience();selectionSaveAt=millis()+1000;persistSelection();
  replacementMode=false;showPanel();return;
 }
 if(line=="SENS:APPLY"){if(selectionSaveAt)persistSelection();if(selectionReturnPage==21)navigate("perfis",21);else if(dataSession())showPanel();else navigate("ajustes",18);return;}
 if(line=="HMI:9"){hmiV9=true;return;}
 if(line=="HMI:10"){hmiV9=hmiV10=true;return;}
 if(line=="UI:RACING"){
  if(!dataSession()){navigate("bluetooth",0);return;}
  if(!hmiV10){status("Instale a interface atualizada para abrir o Racing.");return;}
  if(!racing.enabled){raceEnable(&racing,1);obd.setRacing(true);diagnosticLog.write("RACE","Modo Racing ligado. Velocidade prioritaria.");}
  navigate("racing",16);return;
 }
 if(line=="RACE:TIMES"){if(hmiV10)navigate("tempos",17);return;}
 if(line=="RACE:ZERO"){
  if(activePage==16&&racing.enabled){raceEnable(&racing,1);raceZeroDisplay=true;raceClockShown="";dirty=true;}
  return;
 }
 if(line=="RACE:CLEAR"){
  if(activePage!=17)return;
  if(raceDeletePress(&raceDeleteConfirm,millis())){raceClearHistory(&racing);raceZeroDisplay=true;saveRacing();resetUi();}
  dirty=true;return;
 }
 if(line=="RACE:REARM"){
  raceZeroDisplay=false;
  if(racing.enabled){raceEnable(&racing,1);diagnosticLog.write("RACE","Nova tentativa: aguardando zero confirmado.");dirty=true;}return;
 }
 if(line=="RACE:EXIT"){
  if(raceSavedRevision!=racing.revision)saveRacing();
  raceEnable(&racing,0);obd.setRacing(false);diagnosticLog.write("RACE","Racing desligado; selecao normal restaurada.");showPanel();return;
 }
 if(line=="UI:DTC"){navigate("diagnostico",13);return;}
 if(line=="DTC:READ"){
  if(!dtcBusy)invalidateFreeze();
  if(demoActive){demoDiagnostics();return;}
  if(dtcBusy){obd.cancelDiagnostics();dtcStatus="Cancelando consulta...";dirty=true;return;}
  if(!linkUp){dtcStatus="Conecte o OBD2 na tela Bluetooth.";dirty=true;return;}
  if(busy){dtcStatus="Aguarde a operacao atual terminar.";dirty=true;return;}
  autoStartAt=0;dtcBusy=true;dtcStatus="Preparando consulta...";obd.prepareDiagnostics();enqueue(READ_DTC);dirty=true;return;
 }
 if(line.startsWith("DTC:TAB:")){int i=line.substring(8).toInt();if(i>=0&&i<3){dtcTab=i;dtcPage=0;dirty=true;}return;}
 if(line=="DTC:PREV"||line=="DTC:NEXT"){
  if(line=="DTC:PREV"&&dtcPage)--dtcPage;
  else if(line=="DTC:NEXT"&&(dtcPage+1)*3<dtcGroups[dtcTab].count)++dtcPage;
  dirty=true;return;
 }
 if(line.startsWith("DTC:SELECT:")){
  int row=line.substring(11).toInt();unsigned index=dtcPage*3+row;
  if(row>=0&&row<3&&index<dtcGroups[dtcTab].count){dtcSelected=index;navigate("falha",14);}return;
 }

 // A senha abre uma autorizacao curta e de uso unico; o painel continua lendo.
 if(line=="UPDATE:CANCEL"||line=="AUTH:CANCEL"){updateClear(&updateAccess);navigate((hmiV12||hmiLegacyDesign)?"ajustes":"config",(hmiV12||hmiLegacyDesign)?18:1);return;}
 if(line=="UI:UPDATE"){
  if(activePage!=1&&activePage!=11&&activePage!=18&&activePage!=20){diagnosticLog.write("ACESSO","Pedido de atualizacao fora de Ajustes/Menu bloqueado.");return;}
  if(!hmiV9){
   const char *message="Atualize a interface. Autorize pelo USB com senha.";
   diagnosticLog.write("ACESSO","IHM antiga; senha disponivel pelo USB nesta primeira instalacao.");
   if(activePage==1)text("tInfo",message,55);else text("tMenuStatus",message,56);
   return;
  }
  diagnosticLog.write("ACESSO","Abertura solicitada pela IHM; aguardando senha.");
  updateOpen(&updateAccess,millis());authMessage="Digite a senha de atualizacao.";navigate("senha",15);return;
 }
 if(line.startsWith("AUTH:")){
  if(activePage!=15||!updateAccess.active)return;
  if(line.length()==12&&line.startsWith("AUTH:DIGIT:"))updateDigit(&updateAccess,line[11],millis());
  else if(line=="AUTH:BACK")updateErase(&updateAccess);
  else if(line=="AUTH:CLEAR")updateResetDigits(&updateAccess);
  else if(line=="AUTH:OK"){
   if(updateSubmit(&updateAccess,millis())){
    diagnosticLog.write("ACESSO","Senha aceita; autorizacao de envio por 30s.");navigate("atualizar",12);
   }else{
    authMessage="Senha incorreta. Tente novamente.";
    diagnosticLog.write("ACESSO","Senha incorreta ou acesso temporariamente bloqueado.");
   }
  }
  dirty=true;return;
 }
 if(line=="UPDATE:WIFI"){
  if(activePage!=12||wifiHandoffPending||!updateConsume(&updateAccess,millis()))return;
  wifiHandoffPending=true;wifiHandoffAt=millis();uiOutput.clear();wire("tWifi.txt=\"Preparando atualizacao...\"");Hmi.flush(true);dirty=true;return;
 }

 if(line=="UPDATE:START"){
  if(activePage!=12||!updateConsume(&updateAccess,millis())){
   diagnosticLog.write("ACESSO","Preparacao de envio sem senha bloqueada.");return;
  }
  if(selectionSaveAt)persistSelection();
  pauseAlerts();saveAlertHistory();saveFleet();saveExperience();saveProfiles();saveTrips();
  preferences.putBool("resume_bt",true);
  if(raceSavedRevision!=racing.revision)saveRacing();
  diagnosticLog.write("ACESSO","Atualizacao autorizada pela IHM.");
  NxMaintenance::request(preferences,Hmi,115200,false,true);return;
 }
 if(line=="UPDATE:CONFIRM"){diagnosticLog.write("ACESSO","Confirmacao fora de uma atualizacao concluida ignorada.");return;}
 if(line=="UI:PANEL"){if(selectionSaveAt)persistSelection();showPanel();return;}
 if(line=="UI:SENSORS"){
  selectionReturnPage=activePage;
  if(activePage==21){
   if(profileSelected<0||profileSelected>=PROFILE_MAX||!profileStore.slots[profileSelected].name[0]){profileHint="Selecione um perfil salvo para editar.";dirty=true;return;}
   if(selectionSaveAt)persistSelection();
   activeProfile=profileSelected;selectedSignals=profileStore.slots[profileSelected].mask;obd.setSelection(selectedSignals);persistSelection();saveProfiles();panelPage=0;
  }
  selectorPage=0;navigate("sensores",9);return;
 }
 if(line=="UI:PREV"||line=="UI:NEXT"){
  unsigned pages=(signalCount(selectedSignals)+5)/6;
  if(line=="UI:NEXT"&&panelPage+1<pages)++panelPage;
  else if(line=="UI:PREV"&&panelPage>0)--panelPage;
  showPanel();return;
 }
 if(line=="SENS:PREV"||line=="SENS:NEXT"){
  unsigned pages=(SIGNAL_COUNT+7)/8;selectorPage=(selectorPage+(line=="SENS:PREV"?pages-1:1))%pages;navigate("sensores",9);return;
 }
 if(line.startsWith("SENS:TOGGLE:")){
  if(activePage!=9)return;
  String rs=line.substring(12);int row=rs.toInt();if(rs!=String(row)||row<0||row>7)return;
  unsigned order=selectorPage*8+row;if(order>=SIGNAL_COUNT)return;unsigned index=hmiV12?SELECT_ORDER[order]:order;
  if(replacementMode){
   if(cardReplacementAllowed(selectedSignals,replacementOld,index,dataSession(),pidKnown,pidAvailable)){replacementChoice=index;dirty=true;}
   return;
  }
  unsigned state=panelSensorState(index,SIGNAL_COUNT,dataSession(),pidKnown,pidAvailable);
  if(!panelSensorCanToggle(state,!!(selectedSignals&(1UL<<index)))){
   text("tHint",state==PANEL_SENSOR_PENDING?"Aguardando confirmacao dos PIDs da ECU.":"Sensor nao disponivel neste veiculo.",56);return;
  }
  uint32_t mask=selectedSignals^(1UL<<index);
  if(!mask){text("tHint","Mantenha pelo menos um indicador selecionado.",56);return;}
  if(signalCount(mask)>PANEL_MAX){text("tHint","Limite de 12 indicadores por painel.",56);return;}
  selectedSignals=mask;if(profileSetSignals(&profileStore,activeProfile,mask))profilesDirty=true;obd.setSelection(mask);selectionSaveAt=millis()+1000;
  diagnosticLog.format("SEL","%s %s",SIGNALS[index].label,(mask&(1UL<<index))?"ligado":"desligado");
  dirty=true;return;
 }
 if(line=="LOG:PAUSE"){logLive=!logLive;if(logLive)logEnd=0;dirty=true;return;}
 if(line=="LOG:LIVE"){logLive=true;logEnd=0;dirty=true;return;}
 if(line=="LOG:OLDER"){logLive=false;logEnd=logEnd>8?logEnd-8:1;dirty=true;return;}
 if(line=="LOG:CLEAR"){diagnosticLog.clear();diagnosticLog.write("SYS","Historico limpo. OBD continua.");logLive=true;logEnd=0;dirty=true;return;}
 if(line=="HELLO"){dirty=true;return;}
 if(line=="OBD:TOGGLE"){
  if(!dataSession()){navigate("bluetooth",0);return;}
  if(obdReading||busy||autoStartAt.load()){autoStartAt=0;obd.requestStop();obdStatus="Parando leitura...";if(!busy)enqueue(STOP_OBD);}
  else{autoStartAt=0;obd.prepareStart();enqueue(START_OBD);}
  dirty=true;return;
 }
 if(line=="OBD:START"){if(linkUp&&!busy){autoStartAt=0;obd.prepareStart();enqueue(START_OBD);}return;}
 if(line=="OBD:STOP"){autoStartAt=0;obd.requestStop();if(!busy)enqueue(STOP_OBD);return;}
 if(line=="DISCONNECT"){
  autoStartAt=0;obd.requestStop();disconnectRequested=true;status("Desconectando adaptador...");return;
 }
  if(line=="SCAN") {
    if(busy){
      cancelJob=true;obd.requestStop();autoStartAt=0;
      if(radioMode==LOW_ENERGY)BLEDevice::getScan()->stop();
      status("Cancelamento solicitado. Aguarde...");return;
    }
    if(linkUp){autoStartAt=0;obd.requestStop();disconnectRequested=true;status("Desconectando...");return;}
    deviceCount=0;offset=0;selected=-1;enqueue(SCAN);dirty=true;
  } else if(line=="CANCEL") {
    cancelJob=true;obd.requestStop();
    if(radioMode==LOW_ENERGY && busy) BLEDevice::getScan()->stop();
    if(pairing && radioMode==CLASSIC) SerialBT.confirmReply(false);
    pairReply=0;status("Cancelamento solicitado; aguarde a operacao terminar.");
  } else if(line.startsWith("SELECT:")) {
    int row=line.substring(7).toInt();int index=offset+row;
    if(row>=0 && row<4 && index<deviceCount) {selected=index;status(String("Selecionado: ")+devices[index].name);}
  } else if(line=="UP") {offset=max(0,offset-4);dirty=true;}
  else if(line=="DOWN") {if(offset+4<deviceCount)offset+=4;dirty=true;}
  else if(line=="CONNECT") {
    if(linkUp)showPanel();
    else if(selected<0 || selected>=deviceCount) status("Toque primeiro em um dispositivo da lista.");
    else enqueue(CONNECT,&devices[selected]);
  } else if(line=="DISCONNECT") enqueue(DISCONNECT);
  else if(line=="TEST") enqueue(TEST_OBD);
  else if(line.startsWith("MODE:")) {
    int mode=line.substring(5).toInt();
    if(mode<0 || mode>1)return;
    if(busy || pairing || linkUp) {status("Desconecte antes de trocar o modo Bluetooth.");return;}
    preferences.putUChar("mode",mode);status("Modo salvo. Reiniciando o sistema...");restartAt=millis()+1000;
  } else if(line.startsWith("PIN:")) {
    String pin=line.substring(4);
    if(pin!="1234" && pin!="0000" && pin!="123456")return;
    if(busy || linkUp) {status("Desconecte e aguarde antes de alterar o PIN.");return;}
    pin.toCharArray(pinCode,sizeof(pinCode));pinNumber=pin.toInt();preferences.putString("pin",pin);
    if(radioMode==CLASSIC)SerialBT.setPin(pinCode,pin.length());else BLESecurity::setPassKey(true,pinNumber.load());
    status("PIN salvo no sistema");
  } else if(line=="SSP") {
    if(busy || linkUp) {status("Desconecte e aguarde antes de alterar SSP.");return;}
    useSSP=!useSSP;preferences.putBool("ssp",useSSP);
    status("Pareamento salvo. Reiniciando o sistema...");restartAt=millis()+1000;
  } else if(line=="PAIR:1" || line=="PAIR:0") {
    int answer=line.endsWith("1") ? 1 : 0;pairReply=answer;
    if(pairing && radioMode==CLASSIC)SerialBT.confirmReply(answer==1);
    pairing=false;if(linkUp&&answer)showPanel();else navigate("bluetooth",0);status(answer ? "Confirmacao enviada. Aguarde a conexao." : "Pareamento recusado");
  }
}

#include "PcService.h"
#include "RecorderPc.h"

void processEvents() {
  Event e;
  for(unsigned handled=0;handled<8&&xQueueReceive(events,&e,0)==pdTRUE;++handled) {
    if((demoActive||demoRequested)&&e.type>=OBD_INFO)continue;
    if((demoActive||demoRequested)&&(e.type==LINK_UP||e.type==FOUND||e.type==PAIR_REQUEST||e.type==PASSKEY_DISPLAY))continue;
    if(demoActive&&e.type==LINK_DOWN)continue;
    if(e.type==CONNECT_FAILED){
      bool loading=bootReconnect.active;bootReconnect.active=0;status(e.text);
      if(loading)navigate("bluetooth",0);
    }else if(e.type==KM_BEGIN||e.type==KM_VALUE||e.type==KM_FINISH){
      if(e.at!=kilometerRequest||kilometerSimulated)continue;
      if(e.type==KM_BEGIN){kilometerState=KM_READING;kilometerStatus=e.text;}
      else if(e.type==KM_VALUE){if(e.valid&&e.detail<4&&kilometerCount<KM_MAX_ROWS){char *end=nullptr;uint32_t ecu=strtoul(e.text,&end,16);if(end!=e.text&&*end==0)kilometerRows[kilometerCount++]={ecu,e.number,(uint8_t)e.detail};}}
      else{kilometerBusy=false;kilometerState=e.detail;kilometerStatus=e.text;if(e.detail==KM_CANCELLED||e.detail==KM_ERROR)kilometerCount=0;alertLastDataAt=millis();alertExpected=false;}
      if(kilometerOpen)dirty=true;
    }else if(e.type==FF_BEGIN||e.type==FF_VALUE||e.type==FF_FINISH||e.type==FF_MILEAGE){
      if(e.at!=freezeRequest||frozen.simulated)continue;
      if(e.type==FF_BEGIN){frozen.state=FF_READING;freezeStatus=e.text;}
      else if(e.type==FF_MILEAGE){if(e.valid){frozen.mileage10=e.number;frozen.hasMileage=true;}}
      else if(e.type==FF_VALUE){if(e.detail<FF_FIELD_COUNT&&e.valid){frozen.values[e.detail]=(int32_t)e.number;frozen.valid|=1UL<<e.detail;}}
      else{freezeBusy=false;frozen.state=e.detail;frozen.ecu=e.number;freezeStatus=e.text;
       if(e.detail!=FF_OK&&e.detail!=FF_PARTIAL){frozen.valid=0;frozen.hasMileage=false;}
       alertLastDataAt=millis();alertExpected=false;
      }
      if(freezeOpen)dirty=true;
    }else if(e.type==DTC_CLEAR_FINISH){
      invalidateFreeze();
      dtcBusy=false;dtcStatus=e.text;alertLastDataAt=millis();alertExpected=false;dirty=true;
    }else if(e.type==DTC_BEGIN){
      invalidateFreeze();
      if(racing.enabled)raceInvalidate(&racing,1);
      pauseAlerts();dtcBusy=true;dtcMilKnown=false;dtcReported=0;dtcPage=0;
      for(auto &g:dtcGroups){g.count=0;g.state=DTC_READING;}
      dtcStatus=e.text;dirty=true;
    }else if(e.type==DTC_PROGRESS){dtcStatus=e.text;dirty=true;
    }else if(e.type==DTC_MIL){dtcMilKnown=e.valid;dtcMilOn=strcmp(e.text,"LIGADA")==0;dtcReported=e.number;dirty=true;
    }else if(e.type==DTC_ROW){
      observedRecord(&observedFaults,(uint16_t)e.number,e.text,vehicleClock.confirmed,vehicleClock.day);
      if(e.detail<3){auto &g=dtcGroups[e.detail];if(g.count<DTC_LIMIT){auto &v=g.entries[g.count++];v.value=e.number;snprintf(v.ecu,sizeof(v.ecu),"%s",e.text);}}
      dirty=true;
    }else if(e.type==DTC_RESULT){if(e.detail<3)dtcGroups[e.detail].state=e.number;dirty=true;
    }else if(e.type==DTC_FINISH){
      dtcBusy=false;alertLastDataAt=millis();alertExpected=false;dtcStatus=e.text;
      for(auto &g:dtcGroups)if(g.state==DTC_READING)g.state=e.number==DTC_CANCELLED?DTC_CANCELLED:DTC_ERROR;
      dirty=true;
    }else if(e.type==FOUND) {
      int index=-1;
      for(int i=0;i<deviceCount;++i)if(strcmp(devices[i].mac,e.device.mac)==0) {index=i;break;}
      if(index<0 && deviceCount<MAX_DEVICES)index=deviceCount++;
      if(index>=0)devices[index]=e.device;
      dirty=true;
    } else if(e.type==OBD_CAPS){
      pidAvailable=e.number;pidKnown=e.detail;dirty=true;
    } else if(e.type==OBD_VALUE){
      unsigned index=e.detail;
      if(index<SIGNAL_COUNT){
        indicatorSample(&realIndicators[index],(int32_t)e.number,e.valid);
        readings[index].value=(int32_t)e.number;readings[index].valid=e.valid;
        if(e.valid)readings[index].at=e.at?e.at:millis();
        pcSample(index,(int32_t)e.number,e.valid,e.at?e.at:millis());
        if(index==1){
         uint32_t at=e.at?e.at:millis();
         if(e.valid){if(lastSpeedEventAt)speedPeriod=at-lastSpeedEventAt;lastSpeedEventAt=at;}
         tripSpeed(&trips,e.valid,(unsigned)e.number,at);
        }
        tripSensor(&trips,index,(int32_t)e.number,e.valid);
        if(index==1&&racing.enabled){
         uint32_t revision=racing.revision;
         raceSample(&racing,e.valid,(unsigned)e.number,e.at?e.at:millis());
         if(racing.revision!=revision){
          diagnosticLog.format("RACE","Parcial concluida. 0-100: %lums / 1/4: %lums",
           (unsigned long)racing.lastSplit[RACE_0100],(unsigned long)racing.lastSplit[RACE_QUARTER]);
         }
         if(activePage==16||activePage==17)dirty=true;
        }
        if(panelVisible())dirty=true;
      }
    } else if(e.type==OBD_INFO) {
      obdStatus=e.text;obdReading=e.number==1;
      if(!obdReading){tripPause(&trips);if(racing.enabled)raceInvalidate(&racing,1);}
      dirty=true;
    } else if(e.type==OBD_RAW) {
      obdRaw=e.text;obdRaw.replace("\r"," ");obdRaw.replace("\n"," ");
      if(activePage==10)dirty=true;
    } else if(e.type==OBD_RPM || e.type==OBD_SPEED) {
      int value=e.number==UINT32_MAX ? -1 : static_cast<int>(e.number);
      if(e.type==OBD_RPM) {liveRpm=value;if(value>=0)rpmUpdated=millis();}
      else {liveSpeed=value;if(value>=0)speedUpdated=millis();}
      dirty=true;
    } else if(e.type==LINK_UP) {
      observedFaults={};invalidateKilometers();invalidateFreeze();
      if(e.device.mac[0]){
       preferences.putString("lastmac",e.device.mac);
       preferences.putString("lastname",e.device.name);
       preferences.putUChar("lasttype",e.device.addrType);
      }
      for(auto &g:dtcGroups){g.count=0;g.state=DTC_UNREAD;}dtcMilKnown=false;dtcStatus="Conectado. Toque LER FALHAS para consultar.";
      trips.hold=0;
      alertManualPause=false;alertLastDataAt=millis();alertExpected=false;
      for(auto &v:realIndicators)indicatorClear(&v);
      bootReconnect.active=0;connectionExplicit=false;linkUp=true;peerName=e.device.name[0] ? e.device.name : "Serial Bluetooth / celular";
      status(String("Conectado: ")+peerName);
      panelPage=0;obdStatus="Inicializando leitura automaticamente...";if(racing.enabled&&hmiV10)navigate("racing",16);else showPanel();

    } else if(e.type==LINK_DOWN) {
      observedFaults={};invalidateKilometers();invalidateFreeze();
      for(auto &g:dtcGroups){g.count=0;g.state=DTC_UNREAD;}dtcMilKnown=false;dtcStatus="Adaptador desconectado. Reconecte para consultar.";
      if(trips.active){tripFinish(&trips,1);tripDirty=true;}trips.hold=0;lastSpeedEventAt=speedPeriod=0;
      connectionExplicit=false;linkUp=false;peerName="Nenhum dispositivo conectado";
      liveRpm=-1;liveSpeed=-1;obdStatus="Adaptador Bluetooth desconectado.";
      obdReading=false;pidAvailable=pidKnown=0;
      for(auto &v:readings)v.valid=false;
      status(e.text);
      if(racing.enabled)raceInvalidate(&racing,1);
      if(replacementMode){replacementMode=false;navigate("bluetooth",0);}
      if(!demoRequested&&(uiProtectedPage(activePage)||(uiSession.waiting&&uiProtectedPage(uiSession.target))||activePage==0||activePage==2))navigate("bluetooth",0);
    } else if(e.type==PAIR_REQUEST || e.type==PASSKEY_DISPLAY) {
      pairStarted=millis();pairing=true;navigate("parear",2);
      char code[8];snprintf(code,sizeof(code),"%06lu",static_cast<unsigned long>(e.number));
      pairCode=code;pairTitle=hmiV12&&selected>=0&&selected<deviceCount?devices[selected].name:e.text;dirty=true;
    } else status(e.text);
  }
}
void setup() {
  uiInit(&uiSession);activePage=-1;
  {Preferences meta;if(meta.begin("drive-ota",false)){if(meta.getString("fwVersion","")!=PRODUCT_VERSION)meta.putString("fwVersion",PRODUCT_VERSION);meta.end();}}
  preferences.begin("ep-bt",false);
  bool fastReturn=esp_reset_reason()==ESP_RST_SW&&preferences.getBool("wifi_return",false);preferences.remove("wifi_return");
  bool permit=preferences.getBool("nxpermit",false);
  SerialMemory buffers=serialMemory(permit,preferences.getBool("nxbridge",false),preferences.getBool("nxconfirm",false));
  Serial.setRxBufferSize(buffers.usbRx);Serial.setTxBufferSize(buffers.usbTx);Serial.begin(115200);
  Serial.printf("\nDRIVE " PRODUCT_VERSION " reset=%u\n",(unsigned)esp_reset_reason());bootMemory("inicio setup");
  diagnosticLog.write("BOOT","EPROJECTS DRIVE " PRODUCT_VERSION " / DRIVE Studio USB.");
  Hmi.setRxBufferSize(buffers.hmiRx);Hmi.setTxBufferSize(buffers.hmiTx);Hmi.begin(NEXTION_BAUD,SERIAL_8N1,NEXTION_RX_PIN,NEXTION_TX_PIN);
  MaintenanceInstall::resume(Hmi);
  // Chaves antigas isoladas nao podem reabrir uma manutencao sem senha.
  if(permit&&preferences.getBool("nxconfirm",false))NxMaintenance::completed(Hmi,preferences);
  if(permit&&preferences.getBool("nxbridge",false))NxMaintenance::bridge(Hmi,preferences);
  preferences.putBool("nxbridge",false);preferences.putBool("nxconfirm",false);preferences.putBool("nxpermit",false);
  if(fastReturn&&!permit){NxMaintenance::send(Hmi,"sleep=0");}else NxMaintenance::prepare(Hmi,false);
  RaceStore savedRace;
  if(preferences.getBytesLength("race_v1")==sizeof(savedRace)){
   preferences.getBytes("race_v1",&savedRace,sizeof(savedRace));
   if(!raceLoad(&racing,&savedRace))diagnosticLog.write("ERRO","Historico Racing invalido; ignorado.");
  }
  selectedSignals=panelMask(preferences.getUInt("selmask",DEFAULT_SIGNAL_MASK));
  loadDrive();loadExperience();loadFleet();
  if(!selectedSignals)selectedSignals=DEFAULT_SIGNAL_MASK;
  obd.setSelection(selectedSignals);
  radioMode=preferences.getUChar("mode",0)==1 ? LOW_ENERGY : CLASSIC;
  useSSP=preferences.getBool("ssp",false);
  preferences.getString("pin","1234").toCharArray(pinCode,sizeof(pinCode));pinNumber=strtoul(pinCode,nullptr,10);
  jobs=xQueueCreate(3,sizeof(Job));events=xQueueCreate(48,sizeof(Event));
  if(!jobs || !events) {status("Falha de memoria das filas");return;}
  // Start the filesystem task after the Bluetooth controller/host initialized.
  // Avoid flash mount/format IPC and storage allocations during radio startup.
  NxMaintenance::beforeUpload=Recorder::beforeUpdate;
  reconnectBegin(&bootReconnect,millis(),preferences.getBool("bt_auto",true)&&preferences.getString("lastmac","").length()==17);
  if(!fastReturn)delay(600);command("bkcmd=0");navigate("bluetooth",0);
  if(xTaskCreatePinnedToCore(radioWorker,"bluetooth",8192,nullptr,1,nullptr,0)!=pdPASS){radioBootDone=true;status("Memoria insuficiente para iniciar o radio");}
}
void loop() {
  NxMaintenance::console(preferences,Hmi,pcCommand);
  if(!jobs || !events)return;
  for(unsigned inputBytes=0;inputBytes<256&&Hmi.available();++inputBytes){
   uint8_t c=Hmi.read();int direction=0,physical=-1;
   if(!parser.receiving()&&!touchGesture.used){
    int control=hmiControlByte(&hmiControl,c,&physical);
    if(control){
     if(control==2){
      if(physical==-2){uiSession.permit=0;connectionExplicit=false;resetUi();navigate("bluetooth",0);}
      else if(uiPhysical(&uiSession,physical)<0){int desired=uiSession.active;uiSession.permit=0;navigate(UI_PAGES[desired>=0?desired:0],desired>=0?desired:0);}
     }
     continue;
    }
   }
   if(!parser.receiving()&&gestureByte(&touchGesture,c,(recordingUiOpen||recordingTouchPage())?2:(panelVisible()||activePage==13||activePage==14||(replacementMode&&activePage==9)),millis(),&direction)){
    if(recordingUiOpen&&direction&&uiAction(&uiSession,uiSession.token))recordingSwipe(direction);
    if(!recordingUiOpen&&panelVisible()&&!indicatorOpen&&direction&&signalCount(selectedSignals)>6)handle(String("DO:")+String(uiSession.token)+":"+(direction>0?"UI:NEXT":"UI:PREV"));
    if(replacementMode&&activePage==9&&uiAction(&uiSession,uiSession.token)&&gesturePressPacket(&touchGesture))replacementAwaitPress=false;
    if((touchGesture.tapped||touchGesture.longEvent)&&uiAction(&uiSession,uiSession.token)&&DtcLibraryUi::opened()){DtcLibraryUi::tap(touchGesture.tapX,touchGesture.tapY);}
    else if((touchGesture.tapped||touchGesture.longEvent)&&DtcLibraryUi::shortcut(touchGesture.tapX,touchGesture.tapY)){}
    else if((touchGesture.tapped||touchGesture.longEvent)&&uiAction(&uiSession,uiSession.token)&&recordingTap(touchGesture.tapX,touchGesture.tapY)){}
    else if(activePage==14&&(touchGesture.tapped||touchGesture.longEvent))freezeTap(touchGesture.tapX,touchGesture.tapY);
    else if(activePage==13&&(touchGesture.tapped||touchGesture.longEvent))diagnosticTap(touchGesture.tapX,touchGesture.tapY);
    else if(touchGesture.longEvent&&uiAction(&uiSession,uiSession.token))openReplacement(touchGesture.tapX,touchGesture.tapY);
    else if(touchGesture.tapped&&uiAction(&uiSession,uiSession.token))indicatorTap(touchGesture.tapX,touchGesture.tapY);
    continue;
   }
   if(parser.feed(c))handle(parser.value());
  }
  if(reconnectExpired(&bootReconnect,millis())){
   bootReconnect.active=0;cancelJob=true;pairReply=0;
   status("Reconexao expirou. Selecione o adaptador Bluetooth.");navigate("bluetooth",0);
  }
  serviceUiOutput();
  processEvents();
  if(radioBootDone.load()&&!recorderBootStarted){recorderBootStarted=true;bootMemory("antes REC");Recorder::begin();bootMemory("apos REC");}
  finishFreezeIfIdle();finishKilometersIfIdle();
  static bool previousBusy=false;
  if(previousBusy!=busy.load()){previousBusy=busy.load();dirty=true;}
  serviceDemo();
  Recorder::tick();
  static uint32_t dtcLibraryRevision=0;if(dtcLibraryRevision!=DtcLibrary::revision()){dtcLibraryRevision=DtcLibrary::revision();dirty=true;}
  serviceWifiHandoff();
  static uint32_t recStateRev=0,recViewRev=0,recGraphRev=0;
  if(recStateRev!=Recorder::cached.revision||recViewRev!=Recorder::cachedView.revision||recGraphRev!=Recorder::cachedGraph.revision){recGraphRev=Recorder::cachedGraph.revision;recStateRev=Recorder::cached.revision;recViewRev=Recorder::cachedView.revision;dirty=true;}
  if(!recordingUiOpen&&panelVisible()&&!indicatorOpen&&uiAction(&uiSession,uiSession.token)&&gestureHold(&touchGesture,millis()))openReplacement(touchGesture.tapX,touchGesture.tapY);
  if(uiSession.waiting&&millis()-uiSession.at>1400)navigate(UI_PAGES[uiSession.target],uiSession.target);
  if(uiSession.probe&&millis()-uiSession.probeAt>400){uiSession.probe=0;uiSession.permit=0;}
  if(raceDeleteExpired(&raceDeleteConfirm,millis())){raceDeleteConfirm.armed=0;dirty=true;}
  unsigned raceWasValid=racing.valid;
  raceTick(&racing,millis());
  if(raceWasValid&&!racing.valid&&racing.enabled)diagnosticLog.write("RACE","Velocidade sem amostras: tentativa interrompida.");
  if(racing.enabled&&(activePage==16||activePage==17)&&millis()-lastRaceDraw>60)dirty=true;
  if(hmiV12&&activePage>=20&&activePage<=25&&millis()-driveDrawAt>500)dirty=true;
  if(!demoActive&&(tripDirty||(trips.active&&millis()-tripSavedAt>=60000))&&!racing.running&&!racing.rolling)saveTrips();
  if(!demoActive&&raceSavedRevision!=racing.revision&&!racing.running&&!racing.rolling&&static_cast<int32_t>(millis()-raceSaveAt)>=0)saveRacing();
  if(pairing && millis()-pairStarted>PAIR_TIMEOUT_MS) {
    pairReply=0;if(radioMode==CLASSIC)SerialBT.confirmReply(false);
    pairing=false;navigate("bluetooth",0);status("Tempo de confirmacao esgotado");
  }
  uint32_t staleAfter=max(4000UL,(unsigned long)signalCount(selectedSignals)*1500UL);
  for(unsigned i=0;i<SIGNAL_COUNT;++i){auto &v=readings[i];uint32_t age=i==28?65000:staleAfter;if(v.valid&&millis()-v.at>age){v.valid=false;if(panelVisible())dirty=true;}}
  serviceExperience();serviceFleet();
  if(selectionSaveAt && static_cast<int32_t>(millis()-selectionSaveAt)>=0)persistSelection();
  if(updateExpired(&updateAccess,millis())){
   diagnosticLog.write("ACESSO","Autorizacao expirou; atualizacao bloqueada.");
   updateClear(&updateAccess);navigate((hmiV12||hmiLegacyDesign)?"ajustes":"config",(hmiV12||hmiLegacyDesign)?18:1);
  }
  if(activePage==15&&updateLocked(&updateAccess,millis())&&millis()-authRenderAt>750)dirty=true;
  if(activePage==10&&logLive&&diagnosticLog.revision()!=logRevision&&millis()-logRenderAt>750)dirty=true;
  // Repara tambem numeros constantes sem esperar nova amostra OBD (ex.: temperatura).
  if(panelVisible()&&!indicatorOpen&&panelRepairDue(millis(),panelRepairAt))dirty=true;
  if(indicatorOpen&&panelVisible()&&millis()-indicatorDrawAt>=300)dirty=true;
  if(indicatorResetUntil&&static_cast<int32_t>(millis()-indicatorResetUntil)>=0){indicatorResetUntil=0;dirty=true;}
  if(dirty&&!uiOutput.pending()&&!uiSession.waiting&&millis()-lastRender>(activePage==10?750:(activePage==16?50:120))){
   if(hmiV12){
    if(uiCanDraw(&uiSession)){
     uint32_t frameAt=millis();renderFrame=true;frameAborted=false;frameBytes=0;render();renderFrame=false;uiSession.permit=0;if(millis()-frameAt>120)Serial.printf("UI FRAME pagina=%d bytes=%u tempoMs=%lu pendentes=%u\n",activePage,frameBytes,(unsigned long)(millis()-frameAt),(unsigned)uiOutput.used);
     if(frameAborted){resetUi();dirty=true;}
    }else if(!uiSession.probe){uiProbe(&uiSession,millis());wire("sendme");}
   }else if(hmiLegacyDesign)render();
  }
  if(millis()-lastHeartbeat>=2000) {command("hb=0");lastHeartbeat=millis();}
  if(restartAt && static_cast<int32_t>(millis()-restartAt)>=0&&Recorder::beforeUpdate())ESP.restart();
  pcTick();
  delay(2);
}
