#pragma once
// Only the Arduino/UI task executes this file. Worker results are ticketed, immutable after completion.
uint32_t networkStartedAt=0,busyPaintAt=0,busyLabelTicket=0;bool busyBadge=false;
void cancelNetwork(){if(networkRequest)networkRequest->cancel=true;networkGate.cancel();scanRequested=false;pendingManifest="";}
bool submitNetwork(NetworkJobs::Request*r){
 if(networkRequest)networkRequest->cancel=true;r->ticket=networkGate.start();r->token=settings.getString("token","");
 if(!NetworkJobs::incoming||xQueueSend(NetworkJobs::incoming,&r,0)!=pdTRUE){delete r;networkGate.cancel();working=false;showError("Rede ocupada. Tente novamente em instantes.");return false;}
 networkStartedAt=millis();busyPaintAt=0;busyLabelTicket=0;networkOutstanding++;networkRequest=r;networkUiStep=0;networkUiAt=0;
 if(screen==Progress&&SdPolicy::canExit((SdPolicy::Phase)settings.getUChar("phase",0))){auto box=RecoveryLayout::ChangeNetwork;button(box.x,box.y,box.w,box.h,"Trocar rede");}
 display.flush();Serial.printf("OTA UI: pedido=%lu tipo=%u enfileirado\n",(unsigned long)r->ticket,(unsigned)r->kind);return true;
}
void beginBrowse(bool resume){
 homeStatus="";if(!resume){timing={};libraryOnly=false;}
 if(settings.getString("ssid","").isEmpty()){working=false;showNetworks();return;}
 auto*r=new(std::nothrow) NetworkJobs::Request;if(!r){working=false;showError("Sem memoria para conectar.");return;}
 r->kind=NetworkJobs::Connect;r->flow=resume?NetworkJobs::ResumeConnected:NetworkJobs::BrowseConnected;r->ssid=settings.getString("ssid","");r->password=settings.getString("wifi","");r->savedTime=settings.getUInt("tlsTime",0);progress("Conectando ao Wi-Fi...");submitNetwork(r);
}
void beginReleasePage(unsigned page){auto*r=new(std::nothrow) NetworkJobs::Request;if(!r){showError("Sem memoria para consultar versoes.");return;}r->kind=NetworkJobs::Json;r->flow=NetworkJobs::ReleasePage;r->page=page;r->limit=524288;r->url="https://api.github.com/repos/"+String(REPO)+"/releases/latest";progress("Buscando a atualizacao mais recente...");submitNetwork(r);}
void beginDownload(unsigned next){
 while(next<3&&!(next==0?plan.firmware:next==1?plan.hmi:plan.maintenance))next++;
 if(next==3){if(!phase(SdPolicy::Downloaded)){working=false;showError("Falha registrando arquivos baixados.");return;}recover();return;}
 auto*r=new(std::nothrow) NetworkJobs::Request;if(!r){working=false;showError("Sem memoria para baixar arquivo.");return;}
 r->kind=NetworkJobs::FileDownload;r->flow=next==0?NetworkJobs::FirmwareDone:next==1?NetworkJobs::DisplayDone:NetworkJobs::MaintenanceDone;r->firmware=next==0?job.firmware:next==1?job.hmi:job.maintenance;r->total=r->firmware.size;r->path=next==0?"/drive-update/firmware.bin":next==1?"/drive-update/display.tft":"/drive-update/maintenance.bin";
 progress(next==0?"Baixando atualizacao do sistema":next==1?"Baixando atualizacao da tela":"Baixando componentes do sistema");submitNetwork(r);
}
void beginFileVerification(){auto*r=new(std::nothrow) NetworkJobs::Request;if(!r){working=false;showError("Sem memoria para verificar arquivos.");return;}r->kind=NetworkJobs::VerifyFiles;r->flow=NetworkJobs::FilesVerified;r->firmware=job.firmware;r->hmi=job.hmi;r->maintenance=job.maintenance;r->checkFirmware=plan.firmware;r->checkHmi=plan.hmi;r->checkMaintenance=plan.maintenance;progress("Verificando a atualizacao...");submitNetwork(r);}
void applyNetworkTime(uint32_t utc){if(!utc)return;struct timeval tv={};tv.tv_sec=utc;settimeofday(&tv,nullptr);uint32_t saved=settings.getUInt("tlsTime",0);if(utc>saved&&utc-saved>=300)settings.putUInt("tlsTime",utc);}
String libraryPath(){return "/drive-dtc/"+job.library.hash+".bin";}
bool publishLibrary(){String path=libraryPath();return settings.putString("dtcFile",path)==path.length();}
void libraryConnect(){
 auto*r=new(std::nothrow) NetworkJobs::Request;if(!r){showError("Biblioteca pendente: sem memoria para rede.");return;}
 r->kind=NetworkJobs::Connect;r->flow=NetworkJobs::LibraryConnected;r->ssid=settings.getString("ssid","");r->password=settings.getString("wifi","");r->savedTime=settings.getUInt("tlsTime",0);
 progress("Conectando para atualizar a biblioteca...");submitNetwork(r);
}
void libraryDownload(){
 if(!SD.exists("/drive-dtc")&&!SD.mkdir("/drive-dtc")){showError("Biblioteca pendente: nao foi possivel criar a pasta.");return;}
 auto*r=new(std::nothrow) NetworkJobs::Request;if(!r){showError("Biblioteca pendente: sem memoria para baixar.");return;}
 r->kind=NetworkJobs::FileDownload;r->flow=NetworkJobs::LibraryDone;r->firmware=job.library;r->total=job.library.size;r->path=libraryPath();progress("Baixando biblioteca de diagnostico...");submitNetwork(r);
}
void beginLibrarySync(){
 libraryUpdating=true;working=false;if(!job.libraryCompatible){showError("Biblioteca pendente: atualize o sistema correspondente.");return;}auto*r=new(std::nothrow) NetworkJobs::Request;if(!r){showError("Biblioteca pendente: sem memoria para conferir.");return;}
 r->kind=NetworkJobs::LibraryCheck;r->flow=NetworkJobs::LibraryChecked;r->hasLibrary=true;r->library=job.library;r->libraryPath=libraryPath();r->libraryTrusted=settings.getString("dtcFile","")==r->libraryPath;
 progress("Conferindo biblioteca de diagnostico...");submitNetwork(r);
}
void finishWithLibrary(){if(job.hasLibrary){beginLibrarySync();return;}::completed();}
bool acceptLibraryResult(NetworkJobs::Request&r){
 using namespace NetworkJobs;
 if(r.flow==LibraryChecked||r.flow==LibraryValidated){if(r.ok){if(!publishLibrary()){showError("Biblioteca pendente: falha ao salvar referencia.");return true;}libraryUpdating=false;::completed();}else if(r.flow==LibraryValidated)showError("Biblioteca pendente: arquivo incompativel ou danificado.");else libraryConnect();return true;}
 if(r.flow==LibraryConnected||r.flow==LibraryDone){
  if(!r.ok){working=false;showError("Biblioteca pendente: "+r.error);return true;}
  applyNetworkTime(r.verifiedTime);
  if(r.flow==LibraryConnected){libraryDownload();return true;}
  if(settings.putUInt("sdClock",NetworkJobs::cardClock)!=4){showError("Biblioteca pendente: falha salvando configuracao do cartao.");return true;}
  auto*next=new(std::nothrow) Request;if(!next){showError("Biblioteca pendente: sem memoria para confirmar.");return true;}
  next->kind=LibraryCheck;next->flow=LibraryValidated;next->hasLibrary=true;next->library=job.library;next->libraryPath=libraryPath();next->libraryTrusted=true;progress("Validando biblioteca recebida...");submitNetwork(next);return true;
 }
 return false;
}
void acceptNetworkResult(NetworkJobs::Request&r){
 using namespace NetworkJobs;
 if(acceptLibraryResult(r))return;
 if(!r.ok){scanRequested=false;working=false;showError(r.error.length()?r.error:"Operacao de rede interrompida.");return;}
 applyNetworkTime(r.verifiedTime);
 if(r.flow==ScanDone){scanRequested=false;networks=r.count;for(int i=0;i<networks;i++)cachedWifi[i]=r.wifi[i];if(listOffset>=networks)listOffset=networks>0?(networks-1)/4*4:0;networksPage();return;}
 if(r.flow==BrowseConnected){releaseCount=0;beginReleasePage(1);return;}
 if(r.flow==ResumeConnected){beginDownload(0);return;}
 if(r.flow==ReleasePage){
  cJSON*root=cJSON_Parse(r.body.c_str());if(!cJSON_IsObject(root)){cJSON_Delete(root);showError("Resposta da versao mais recente invalida.");return;}
  Release candidate;candidate.tag=str(root,"tag_name");candidate.manifest=str(root,"manifest");String digest=str(root,"manifestSha");candidate.manifestSize=number(root,"manifestSize");if(digest.startsWith("sha256:")&&SdPolicy::hashText(digest.c_str()+7)&&candidate.manifestSize&&candidate.manifestSize<=8192)candidate.manifestHash=digest.substring(7);else candidate.manifestSize=0;bool stable=cJSON_IsFalse(cJSON_GetObjectItem(root,"draft"))&&cJSON_IsFalse(cJSON_GetObjectItem(root,"prerelease"));cJSON_Delete(root);
  auto decision=LatestPolicy::decide(candidate.tag.c_str(),settings.getString("fwVersion","").c_str(),RECOVERY_BUILD_VERSION);
  if(!stable||decision==LatestPolicy::Invalid||!githubUrl(candidate.manifest)){showError("A versao mais recente nao e compativel com este aparelho.");return;}
  if(decision==LatestPolicy::NoUpdate){noUpdates();return;}
  releases[0]=candidate;releaseCount=1;listOffset=0;chooseRelease(0);return;
 }
 if(r.flow==ManifestDone){
  if(!decodeJob(r.body)){showError(failure);return;}if(!SdExperience::same(r.expectedVersion.c_str(),job.version.c_str())){showError("Versao do manifesto difere da versao escolhida.");return;}
  pendingManifest=r.body;auto*next=new(std::nothrow) Request;if(!next){showError("Sem memoria para comparar versoes.");return;}next->kind=Inspect;next->flow=InspectDone;next->firmware=job.firmware;next->hmi=job.hmi;next->maintenance=job.maintenance;next->hasMaintenance=job.hasMaintenance;next->hasLibrary=job.hasLibrary&&job.libraryCompatible;next->library=job.library;next->libraryPath=libraryPath();next->libraryTrusted=settings.getString("dtcFile","")==next->libraryPath;String installedHash=settings.getString("hmiSha","");bool differs=observedUiKnown&&settings.getUInt("hmiSig",0)==observedUiSignature&&installedHash.length()&&installedHash!=job.hmi.hash;next->checkHmi=SdPolicy::choose(false,observedUiKnown,observedUiVersion,observedUiSignature,job.uiVersion,job.uiSignature,differs).hmi;progress("Comparando firmware e interface...");submitNetwork(next);return;
 }
 if(r.flow==InspectDone){
  String hash=settings.getString("hmiSha","");bool hashDiff=observedUiKnown&&settings.getUInt("hmiSig",0)==observedUiSignature&&hash.length()&&hash!=job.hmi.hash;
  plan=SdPolicy::choose(r.firmwareMatch,observedUiKnown,observedUiVersion,observedUiSignature,job.uiVersion,job.uiSignature,hashDiff);plan.maintenance=job.hasMaintenance&&!r.maintenanceMatch;
  if(!plan.firmware&&!plan.hmi&&!plan.maintenance){
   if(job.hasLibrary&&!job.libraryCompatible){showError("Biblioteca pendente: catalogo requer outra versao do sistema.");return;}
   if(job.hasLibrary&&!r.cachedLibrary){libraryOnly=true;uint32_t seconds=SdExperience::ceildiv(job.library.size,max((uint32_t)4096,settings.getUInt("netRate",262144)))+8;timing={seconds,0,0,2,seconds+2};summary();return;}
   if(job.hasLibrary&&!publishLibrary()){showError("Biblioteca pendente: falha ao salvar referencia.");return;}noUpdates();return;
  }libraryOnly=false;
  uint32_t missing=0;if(plan.firmware&&!r.cachedFirmware)missing+=job.firmware.size;if(plan.hmi&&!r.cachedHmi)missing+=job.hmi.size;if(plan.maintenance&&!r.cachedMaintenance)missing+=job.maintenance.size;
  timing=SdExperience::estimate(plan,job.firmware.size,job.hmi.size,missing,settings.getUInt("netRate",262144),job.maintenance.size);if(job.hasLibrary&&!r.cachedLibrary){uint32_t extra=SdExperience::ceildiv(job.library.size,max((uint32_t)4096,settings.getUInt("netRate",262144)))+8;timing.download+=extra;timing.total+=extra;}summary();return;
 }
 if(r.flow==FirmwareDone||r.flow==DisplayDone||r.flow==MaintenanceDone){if(settings.getUInt("sdClock",SdClockPolicy::Default)!=NetworkJobs::cardClock&&settings.putUInt("sdClock",NetworkJobs::cardClock)!=4){working=false;showError("Falha salvando configuracao do cartao.");return;}if(r.elapsed>1000&&r.bytes.load()){uint64_t rate=(uint64_t)r.bytes.load()*1000/r.elapsed;settings.putUInt("netRate",min((uint32_t)2097152,max((uint32_t)4096,(uint32_t)rate)));}beginDownload(r.flow==FirmwareDone?1:r.flow==DisplayDone?2:3);return;}
 if(r.flow==FilesVerified){payloadsChecked=true;recover();return;}
}
void cancelToHome(){auto stage=(SdPolicy::Phase)settings.getUChar("phase",0);if(!SdPolicy::canExit(stage))return;cancelNetwork();working=false;if(stage!=SdPolicy::Idle&&!phase(SdPolicy::Idle)){showError("Falha registrando cancelamento.");return;}homeStatus="Operacao cancelada. Voce pode buscar novamente.";home();}
void busyFeedback(uint32_t now){auto*r=networkRequest;if(!r||screen!=Progress)return;bool waiting=r->kind!=NetworkJobs::FileDownload||!r->bytes.load();decorativeDrawing=true;
 if(!waiting){if(busyBadge){boxText(316,152,144,20,"",MUTED,CARD,0,1);busyBadge=false;}decorativeDrawing=false;return;}
 if(now-busyPaintAt<200){decorativeDrawing=false;return;}busyPaintAt=now;uint32_t seconds=(now-networkStartedAt)/1000;
 if(nativeUi)nText("tPct",String(seconds));else boxText(316,80,144,72,String(seconds),ORANGE,CARD,2,1);
 if(busyLabelTicket!=r->ticket){boxText(316,152,144,20,"segundos",MUTED,CARD,0,1);busyLabelTicket=r->ticket;busyBadge=true;}
 cmd("fill 20,185,440,8,"+String(BORDER));unsigned x=20+((now-networkStartedAt)/40)%360;cmd("fill "+String(x)+",185,80,8,"+String(ORANGE));decorativeDrawing=false;
}
void networkTick(){
 NetworkJobs::Request*r=nullptr;
 if(NetworkJobs::completed)while(xQueueReceive(NetworkJobs::completed,&r,0)==pdTRUE){if(networkOutstanding)networkOutstanding--;bool current=r==networkRequest&&networkGate.finish(r->ticket);if(r==networkRequest)networkRequest=nullptr;if(current&&!r->cancel.load())acceptNetworkResult(*r);delete r;}
 r=networkRequest;if(!r||!networkGate.current(r->ticket))return;
 uint32_t now=millis();busyFeedback(now);if(now-networkUiAt<200)return;networkUiAt=now;
 if(r->kind==NetworkJobs::Connect){unsigned step=r->step.load();if(step!=networkUiStep){networkUiStep=step;progress(step==2?"Preparando conexao...":"Conectando ao Wi-Fi...");if(SdPolicy::canExit((SdPolicy::Phase)settings.getUChar("phase",0))){auto b=RecoveryLayout::ChangeNetwork;button(b.x,b.y,b.w,b.h,"Trocar rede");}}}
 if(r->kind==NetworkJobs::FileDownload&&r->step.load()!=networkUiStep){networkUiStep=r->step.load();progress("Tentando baixar novamente...");}
 if(r->kind==NetworkJobs::FileDownload&&r->bytes.load())progress(progressMessage,r->bytes.load(),r->total);
}
