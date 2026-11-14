#pragma once
// Only the Arduino/UI task executes this file. Worker results are ticketed, immutable after completion.
void cancelNetwork(){if(networkRequest)networkRequest->cancel=true;networkGate.cancel();scanRequested=false;pendingManifest="";}
bool submitNetwork(NetworkJobs::Request*r){
 if(networkRequest)networkRequest->cancel=true;r->ticket=networkGate.start();r->token=settings.getString("token","");
 if(!NetworkJobs::incoming||xQueueSend(NetworkJobs::incoming,&r,0)!=pdTRUE){delete r;networkGate.cancel();working=false;showError("Rede ocupada. Tente novamente em instantes.");return false;}
 networkOutstanding++;networkRequest=r;networkUiStep=0;networkUiAt=0;
 if(screen==Progress&&SdPolicy::canExit((SdPolicy::Phase)settings.getUChar("phase",0))){auto box=RecoveryLayout::ChangeNetwork;button(box.x,box.y,box.w,box.h,"Trocar rede");}
 display.flush();Serial.printf("OTA UI: pedido=%lu tipo=%u enfileirado\n",(unsigned long)r->ticket,(unsigned)r->kind);return true;
}
void beginBrowse(bool resume){
 homeStatus="";if(!resume)timing={};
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
void acceptNetworkResult(NetworkJobs::Request&r){
 using namespace NetworkJobs;
 if(!r.ok){scanRequested=false;working=false;showError(r.error.length()?r.error:"Operacao de rede interrompida.");return;}
 applyNetworkTime(r.verifiedTime);
 if(r.flow==ScanDone){scanRequested=false;networks=r.count;for(int i=0;i<networks;i++)cachedWifi[i]=r.wifi[i];listOffset=0;networksPage();return;}
 if(r.flow==BrowseConnected){releaseCount=0;beginReleasePage(1);return;}
 if(r.flow==ResumeConnected){beginDownload(0);return;}
 if(r.flow==ReleasePage){
  cJSON*root=cJSON_Parse(r.body.c_str());if(!cJSON_IsObject(root)){cJSON_Delete(root);showError("Resposta da versao mais recente invalida.");return;}
  Release candidate;candidate.tag=str(root,"tag_name");candidate.manifest=str(root,"manifest");bool stable=cJSON_IsFalse(cJSON_GetObjectItem(root,"draft"))&&cJSON_IsFalse(cJSON_GetObjectItem(root,"prerelease"));cJSON_Delete(root);
  auto decision=LatestPolicy::decide(candidate.tag.c_str(),settings.getString("fwVersion","").c_str(),RECOVERY_BUILD_VERSION);
  if(!stable||decision==LatestPolicy::Invalid||!githubUrl(candidate.manifest)){showError("A versao mais recente nao e compativel com este aparelho.");return;}
  if(decision==LatestPolicy::NoUpdate){noUpdates();return;}
  releases[0]=candidate;releaseCount=1;listOffset=0;chooseRelease(0);return;
 }
 if(r.flow==ManifestDone){
  if(!decodeJob(r.body)){showError(failure);return;}if(!SdExperience::same(r.expectedVersion.c_str(),job.version.c_str())){showError("Versao do manifesto difere da versao escolhida.");return;}
  pendingManifest=r.body;auto*next=new(std::nothrow) Request;if(!next){showError("Sem memoria para comparar versoes.");return;}next->kind=Inspect;next->flow=InspectDone;next->firmware=job.firmware;next->hmi=job.hmi;next->maintenance=job.maintenance;next->hasMaintenance=job.hasMaintenance;progress("Comparando firmware e interface...");submitNetwork(next);return;
 }
 if(r.flow==InspectDone){
  String hash=settings.getString("hmiSha","");bool hashDiff=observedUiKnown&&settings.getUInt("hmiSig",0)==observedUiSignature&&hash.length()&&hash!=job.hmi.hash;
  plan=SdPolicy::choose(r.firmwareMatch,observedUiKnown,observedUiVersion,observedUiSignature,job.uiVersion,job.uiSignature,hashDiff);plan.maintenance=job.hasMaintenance&&!r.maintenanceMatch;
  if(!plan.firmware&&!plan.hmi&&!plan.maintenance){noUpdates();return;}
  uint32_t missing=0;if(plan.firmware&&!r.cachedFirmware)missing+=job.firmware.size;if(plan.hmi&&!r.cachedHmi)missing+=job.hmi.size;if(plan.maintenance&&!r.cachedMaintenance)missing+=job.maintenance.size;
  timing=SdExperience::estimate(plan,job.firmware.size,job.hmi.size,missing,settings.getUInt("netRate",262144),job.maintenance.size);summary();return;
 }
 if(r.flow==FirmwareDone||r.flow==DisplayDone||r.flow==MaintenanceDone){if(settings.getUInt("sdClock",4000000)!=NetworkJobs::cardClock&&settings.putUInt("sdClock",NetworkJobs::cardClock)!=4){working=false;showError("Falha salvando configuracao do cartao.");return;}if(r.elapsed>1000&&r.bytes.load()){uint64_t rate=(uint64_t)r.bytes.load()*1000/r.elapsed;settings.putUInt("netRate",min((uint32_t)2097152,max((uint32_t)4096,(uint32_t)rate)));}beginDownload(r.flow==FirmwareDone?1:r.flow==DisplayDone?2:3);return;}
 if(r.flow==FilesVerified){payloadsChecked=true;recover();return;}
}
void networkTick(){
 NetworkJobs::Request*r=nullptr;
 if(NetworkJobs::completed)while(xQueueReceive(NetworkJobs::completed,&r,0)==pdTRUE){if(networkOutstanding)networkOutstanding--;bool current=r==networkRequest&&networkGate.finish(r->ticket);if(r==networkRequest)networkRequest=nullptr;if(current&&!r->cancel.load())acceptNetworkResult(*r);delete r;}
 r=networkRequest;if(!r||!networkGate.current(r->ticket))return;
 uint32_t now=millis();if(now-networkUiAt<200)return;networkUiAt=now;
 if(r->kind==NetworkJobs::Connect){unsigned step=r->step.load();if(step!=networkUiStep){networkUiStep=step;progress(step==2?"Preparando conexao...":"Conectando ao Wi-Fi...");if(SdPolicy::canExit((SdPolicy::Phase)settings.getUChar("phase",0))){auto b=RecoveryLayout::ChangeNetwork;button(b.x,b.y,b.w,b.h,"Trocar rede");}}}
 if(r->kind==NetworkJobs::FileDownload&&r->step.load()!=networkUiStep){networkUiStep=r->step.load();progress("Tentando baixar novamente...");}
 if(r->kind==NetworkJobs::FileDownload&&r->bytes.load())progress(progressMessage,r->bytes.load(),r->total);
}
