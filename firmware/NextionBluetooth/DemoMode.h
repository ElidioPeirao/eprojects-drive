#pragma once
RaceEngine demoSavedRace={};TripHistory demoSavedTrips={};
uint32_t demoRequestedAt=0,demoSampleAt=0;bool demoSaved=false;
void demoDiagnostics(){
 observedFaults={};invalidateKilometers();invalidateFreeze();
 for(auto &g:dtcGroups){g.count=0;g.state=DTC_OK;}
 dtcGroups[0].count=1;dtcGroups[0].entries[0].value=0x0300;strcpy(dtcGroups[0].entries[0].ecu,"SIMULADO");
 dtcGroups[1].count=1;dtcGroups[1].entries[0].value=0x0108;strcpy(dtcGroups[1].entries[0].ecu,"SIMULADO");
 dtcBusy=false;dtcMilKnown=true;dtcMilOn=true;dtcReported=1;dtcPage=0;dtcStatus="SIMULACAO. Nenhuma consulta ao veiculo.";dirty=true;
}
void stopDemo(){
 observedFaults={};invalidateKilometers();invalidateFreeze();
 demoRequested=false;demoFaultRule=-1;raceZeroDisplay=false;raceDeleteConfirm.armed=0;
 if(demoActive.exchange(false)){
  demo.active=0;
  if(demoSaved){racing=demoSavedRace;raceEnable(&racing,0);trips=demoSavedTrips;raceSavedRevision=racing.revision;}
  demoSaved=false;obdReading=false;pidAvailable=pidKnown=0;lastSpeedEventAt=speedPeriod=0;tripDirty=false;
  for(auto &v:readings)v.valid=false;
  for(auto &g:dtcGroups){g.count=0;g.state=DTC_UNREAD;}dtcMilKnown=false;dtcStatus="Conecte o OBD para consultar falhas reais.";
  obd.setRacing(false);obd.setSelection(selectedSignals);diagnosticLog.write("TESTE","Teste encerrado. Viagens e recordes reais restaurados.");
 }
 cancelJob=false;settingsReturn=0;dtcBusy=false;statusText="Modo teste desativado.";resetUi();dirty=true;
}
bool handleDemo(const String &line){
 if(demoRequested&&activePage==25&&line=="UI:SETTINGS"){stopDemo();return false;}
 if(line=="UI:DEMO"){navigate("teste",25);return true;}
 if(line.startsWith("DEMO:")){
  if(activePage!=25)return true;
  if(line=="DEMO:TOGGLE"){
   if(demoActive||demoRequested){stopDemo();navigate("teste",25);}
   else{
    demoRequested=true;demoRequestedAt=millis();radioQuiescent=false;
    cancelJob=true;pairReply=0;obd.requestStop();autoStartAt=0;disconnectRequested=true;
    statusText="Parando a conexao real antes do teste.";dirty=true;
   }
  }else if(demoActive){
   if(line=="DEMO:ZERO")demoScenario(&demo,1,millis());
   else if(line=="DEMO:RUN")demoScenario(&demo,2,millis());
   else if(line=="DEMO:AUTO")demoScenario(&demo,0,millis());
   dirty=true;
  }
  return true;
 }
 if(demoActive){
  if(line=="CONNECT"){showPanel();return true;}
  if(line=="SCAN"||line=="DISCONNECT"){stopDemo();navigate("bluetooth",0);return true;}
  if(line=="TEST"||line.startsWith("CFG:")||line.startsWith("MODE:")){
   statusText="Desative o Modo Teste para usar Bluetooth.";dirty=true;return true;
  }
  if(line=="OBD:START"||line=="OBD:STOP"||line=="OBD:TOGGLE"){
   obdReading=line=="OBD:START"|| (line=="OBD:TOGGLE"&&!obdReading);
   if(!obdReading){tripPause(&trips);raceInvalidate(&racing,1);}
   dirty=true;return true;
  }
 }
 return false;
}
void serviceDemo(){
 if(demoRequested&&radioQuiescent&&!busy){
  observedFaults={};invalidateKilometers();invalidateFreeze();
  // A confirmacao vem do estado fisico do radio, nao apenas do cache da interface.
  if(linkUp){linkUp=false;if(trips.active){tripFinish(&trips,1);tripDirty=true;}}
  // Snapshot somente depois que a sessao real foi encerrada e os eventos drenados.
  if(raceSavedRevision!=racing.revision)saveRacing();if(tripDirty)saveTrips();
  demoSavedRace=racing;demoSavedTrips=trips;demoSaved=true;
  for(auto &v:demoIndicators)indicatorClear(&v);
  racing={};tripInit(&trips);raceSavedRevision=0;tripDirty=false;
  for(auto &v:readings)v.valid=false;
  for(auto &g:dtcGroups){g.count=0;g.state=DTC_UNREAD;}dtcMilKnown=false;dtcBusy=false;
  raceZeroDisplay=false;raceDeleteConfirm.armed=0;demoInit(&demo,millis());demoSampleAt=millis()-100;demoActive=true;demoRequested=false;settingsReturn=11;
  preferences.putBool("resume_bt",false);deviceCount=0;selected=-1;
  pidAvailable=pidKnown=ALL_SIGNAL_MASK;obdReading=true;obdStatus="MODO TESTE / valores simulados";
  resetUi();dirty=true;diagnosticLog.write("TESTE","Simulacao ativa; transporte real parado; persistencia de dados ficticios bloqueada.");
 }
 if(demoRequested&&millis()-demoRequestedAt>22000){demoRequested=false;statusText="Radio ocupado. Aguarde e tente ativar novamente.";dirty=true;}
 if(!demoActive||!obdReading||millis()-demoSampleAt<100||demoAlertsFreeze())return;
 uint32_t now=millis();demoSampleAt=now;demoTick(&demo,now);demoAlterAlerts();
 for(unsigned i=0;i<SIGNAL_COUNT;++i){indicatorSample(&demoIndicators[i],demo.values[i],1);readings[i].value=demo.values[i];readings[i].valid=true;readings[i].at=now;tripSensor(&trips,i,demo.values[i],1);}
 tripSpeed(&trips,1,demo.speed,now);
 if(lastSpeedEventAt)speedPeriod=now-lastSpeedEventAt;lastSpeedEventAt=now;
 if(racing.enabled)raceSample(&racing,1,demo.speed,now);
 if(panelVisible()||activePage==16||activePage==17||activePage==25||activePage==23||activePage==24)dirty=true;
}
