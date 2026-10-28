#pragma once
PanelExperience &currentExperience(){return experienceStore.slots[activeProfile>=0&&activeProfile<PROFILE_MAX?activeProfile:EXPERIENCE_FREE];}
unsigned experienceSlot(){return activeProfile>=0&&activeProfile<PROFILE_MAX?(unsigned)activeProfile:EXPERIENCE_FREE;}
const PanelExperience &visibleExperience(){return styleEditing&&activePage>=30&&activePage<=32?styleDraft:currentExperience();}
void saveExperience(){
 experienceSeal(&experienceStore);
 if(preferences.putBytes("experience_v1",&experienceStore,sizeof(experienceStore))!=sizeof(experienceStore))diagnosticLog.write("ERRO","Falha salvando alertas/aparencia.");
}
void saveAlertHistory(){
 if(experienceDemo)return;
 alertHistorySeal(&alertHistory);
 if(preferences.putBytes("alerts_v1",&alertHistory,sizeof(alertHistory))==sizeof(alertHistory)){alertHistorySavedAt=millis();alertHistoryDirty=false;}
 else diagnosticLog.write("ERRO","Falha salvando historico de alertas.");
}
void loadExperience(){
 experienceInit(&experienceStore);ExperienceStore saved;
 if(preferences.getBytesLength("experience_v1")==sizeof(saved)){preferences.getBytes("experience_v1",&saved,sizeof(saved));experienceLoad(&experienceStore,&saved);}
 alertHistoryInit(&alertHistory);AlertHistory past;
 if(preferences.getBytesLength("alerts_v1")==sizeof(past)){preferences.getBytes("alerts_v1",&past,sizeof(past));if(alertHistoryValid(&past))alertHistory=past;}
 for(unsigned i=0;i<alertHistory.count;++i)if(alertHistory.rows[i].active){alertHistory.rows[i].active=0;alertHistory.rows[i].uncertain=1;alertHistory.rows[i].reason=3;alertHistoryDirty=true;}
 alertBoot=preferences.getUInt("alert_boot",0)+1;if(!alertBoot)alertBoot=1;preferences.putUInt("alert_boot",alertBoot);
 lastExperienceSlot=experienceSlot();alertLastDataAt=millis();styleAppliedBrightness=-1;
}
void cloneExperience(unsigned from,unsigned to){if(to>=EXPERIENCE_SLOTS)return;experienceStore.slots[to]=experienceStore.slots[from<EXPERIENCE_SLOTS?from:EXPERIENCE_FREE];saveExperience();}
void resetExperienceSlot(unsigned slot){if(slot>=EXPERIENCE_SLOTS)return;experienceDefaults(&experienceStore.slots[slot]);saveExperience();}
void pauseAlerts(){
 uint32_t before=alertRuntime.revision;alertEndAll(&alertRuntime,&alertHistory,millis(),2);alertExpected=false;
 if(alertRuntime.revision!=before){alertHistoryDirty=true;dirty=true;}
}
void demoAlterAlerts(){
 if(demoFaultRule<0||static_cast<int32_t>(millis()-demoFaultUntil)>=0){demoFaultRule=-1;return;}
 if(demoFaultRule==7)return;
 const auto &d=ALERT_DEFS[demoFaultRule];const auto &c=currentExperience().alerts[demoFaultRule];
 demo.values[d.signal]=c.limit+(d.low?-1:1)*(d.hysteresis+d.step*4);
}
bool demoAlertsFreeze(){return demoActive&&demoFaultRule==7&&static_cast<int32_t>(demoFaultUntil-millis())>0;}
String alertValue(unsigned rule,int32_t value){
 if(rule>=ALERT_COUNT)return "---";
 if(rule==7)return String(value)+" s";
 char b[24];signalFormat(ALERT_DEFS[rule].signal,value,b,sizeof(b));String out=b;out.replace('.',',');return out+" "+SIGNALS[ALERT_DEFS[rule].signal].unit;
}
void experienceText(const char *name,const String &value,unsigned slot,uint16_t color=65535){
 if(slot>=24)return;
 if(experienceShown[slot]!=value){text(name,value,62);experienceShown[slot]=value;}
 if(experienceColors[slot]!=color){command(String(name)+".pco="+String(color));experienceColors[slot]=color;}
}
void serviceExperience(){
 if(millis()-experienceTickAt<50)return;experienceTickAt=millis();
 const bool simulated=demoActive.load();
 if(simulated!=experienceDemo){
  pauseAlerts();
  if(simulated){saveAlertHistory();realAlertHistory=alertHistory;alertHistoryInit(&alertHistory);}
  else alertHistory=realAlertHistory;
  alertRuntime={};experienceDemo=simulated;alertManualPause=false;alertExpected=false;alertLastDataAt=millis();demoFaultRule=-1;alertHistoryDirty=false;alertDetailId=0;alertListPage=0;dirty=true;
 }
 unsigned slot=experienceSlot();
 if(slot!=lastExperienceSlot){pauseAlerts();lastExperienceSlot=slot;styleAppliedBrightness=-1;resetUi();dirty=true;}
 if(demoRequested||dtcBusy||freezeBusy||kilometerBusy){pauseAlerts();return;}
 uint32_t now=millis();const auto &c=currentExperience();obd.setWatchMask(alertWatchMask(c.alerts)|fleetWatchMask());
 if(dataSession()&&obdReading&&!alertManualPause){
  for(unsigned i=0;i<SIGNAL_COUNT;++i)if(readings[i].valid&&now-readings[i].at<=10000&&static_cast<int32_t>(readings[i].at-alertLastDataAt)>0){alertLastDataAt=readings[i].at;alertExpected=true;}
 }
 AlertInput in={};in.now=now;in.session=alertBoot;in.lastDataAt=alertLastDataAt;in.known=pidKnown;in.available=pidAvailable;in.expected=alertExpected;in.reading=obdReading;in.connected=dataSession();
 for(unsigned i=0;i<SIGNAL_COUNT;++i){in.values[i]=readings[i].value;in.at[i]=readings[i].at;if(readings[i].valid)in.valid|=1UL<<i;}
 uint32_t before=alertRuntime.revision;alertEvaluate(&alertRuntime,&alertHistory,c.alerts,&in);
 if(before!=alertRuntime.revision){alertHistoryDirty=true;dirty=true;}
 if(!experienceDemo&&((alertHistoryDirty&&now-alertHistorySavedAt>1000)||(alertActiveCount(&alertRuntime)&&now-alertHistorySavedAt>=30000)))saveAlertHistory();
 if((activePage>=26&&activePage<=32)&&now-experienceDrawAt>400)dirty=true;
}
void renderExperienceHeader(){
 const auto &v=visibleExperience();unsigned brightness=v.nightMode?v.night:v.day;
 if(styleAppliedBrightness!=(int)brightness){command("dim="+String(brightness));styleAppliedBrightness=brightness;}
 int a=alertPriority(&alertRuntime,currentExperience().alerts);
 String caption;uint16_t color=experienceAccent(v.accent);
 if(a>=0){caption=String(alertRuntime.states[a].ack?"* ":"! ")+ALERT_DEFS[a].name;unsigned extra=alertActiveCount(&alertRuntime);if(extra>1)caption+=" +"+String(extra-1);color=currentExperience().alerts[a].severity==2?63488:65504;}
 else if(!fleetHeader(caption,color))caption=panelVisible()?profileTitle():"DRIVE";
 String key=caption+":"+String(color);
 if(key!=bannerShown){text("tBanner",caption,24);command("tBanner.pco="+String(color));bannerShown=key;}
 if(!experienceChrome){
  // Bordas existentes recebem somente um pequeno destaque; nenhum novo bitmap de tema.
  if(panelVisible()){
   unsigned n=activePage-2;
   for(unsigned i=0;i<n;++i){const auto &box=VALUE_BOXES[activePage-3][i];command("line "+String(box.x)+","+String(box.y-3)+","+String(box.x+box.w-1)+","+String(box.y-3)+","+String(experienceAccent(v.accent)));}
  }
  experienceChrome=true;
 }
}
void renderExperience(){
 const auto &c=currentExperience();uint16_t accent=experienceAccent(c.accent);
 if(activePage==26){
  experienceText("tOwner",profileTitle(),0,accent);
  experienceText("tPage",String(alertConfigPage+1)+" / 2",1,38066);
  for(unsigned row=0;row<4;++row){unsigned i=alertConfigPage*4+row;auto &rule=c.alerts[i];String a="tA"+String(row),b="tAS"+String(row);
   experienceText(a.c_str(),ALERT_DEFS[i].name,2+row*2);
   String info=rule.enabled?(String(rule.severity==2?"CRITICO":"ATENCAO")+" / "+alertValue(i,rule.limit)):"DESATIVADO";
   int sig=ALERT_DEFS[i].signal;
   if(rule.enabled&&sig>=0){
    if((pidKnown&(1UL<<sig))&&!(pidAvailable&(1UL<<sig)))info+=" / SEM PID";
    else if(!readings[sig].valid||millis()-readings[sig].at>ALERT_DEFS[i].freshMs)info+=" / SEM LEITURA";
   }
   experienceText(b.c_str(),info,3+row*2,rule.enabled?(rule.severity==2?63488:65504):38066);
  }
 }else if(activePage==27){
  experienceText("tTitle",ALERT_DEFS[alertEditing].name,0,accent);
  experienceText("tEnabled",alertDraft.enabled?"LIGADO":"DESLIGADO",1,alertDraft.enabled?2016:38066);
  experienceText("tSeverity",alertDraft.severity==2?"CRITICO":"ATENCAO",2,alertDraft.severity==2?63488:65504);
  experienceText("tLimit",alertValue(alertEditing,alertDraft.limit),3);
  int sig=ALERT_DEFS[alertEditing].signal;String support=alertEditing==7?"Detecta interrupcao apos receber dados.":demoActive?"SIMULADO":sig>=0&&(pidKnown&(1UL<<sig))?pidAvailable&(1UL<<sig)?"PID disponivel":"VEICULO SEM ESTE PID":"Suporte ainda nao confirmado.";
  experienceText("tHint",experienceHint.length()?experienceHint:support,4,38066);
 }else if(activePage==28){
  experienceText("tTab",alertHistoryTab?"HISTORICO":"ATIVOS",0,accent);
  unsigned count=alertHistoryTab?alertHistory.count:alertActiveCount(&alertRuntime),pages=max(1U,(count+2)/3);if(alertListPage>=pages)alertListPage=pages-1;
  experienceText("tPage",String(alertListPage+1)+" / "+String(pages),1,38066);
  for(unsigned row=0;row<3;++row){
   unsigned at=alertListPage*3+row;const AlertRecord *record=nullptr;unsigned rule=ALERT_COUNT;
   if(alertHistoryTab){if(at<alertHistory.count){record=&alertHistory.rows[at];rule=record->rule;}}
   else{unsigned n=0;for(unsigned i=0;i<ALERT_COUNT;++i)if(alertRuntime.states[i].active){if(n++==at){rule=i;record=alertRecord(&alertHistory,alertRuntime.states[i].recordId);break;}}}
   String a="tA"+String(row),b="tAS"+String(row);
   experienceText(a.c_str(),rule<ALERT_COUNT?String(ALERT_DEFS[rule].name)+(record&&record->severity==2?" / CRITICO":""):"---",2+row*2,rule<ALERT_COUNT?(record&&record->severity==2?63488:65504):38066);
   String info=record?alertValue(rule,record->peak)+" / "+String(record->duration/1000)+"s"+(record->active?(record->uncertain?" / SEM LEITURA":record->ack?" / RECONHECIDO":" / ATIVO"):" / ENCERRADO"):rule<ALERT_COUNT?"Ativo / sem registro":"";
   experienceText(b.c_str(),info,3+row*2,38066);
  }
  experienceText("tInfo",demoActive?"MODO TESTE / historico separado":count?String(count)+" ocorrencias":"Nenhum alerta nesta lista.",9,38066);
 }else if(activePage==29){
  AlertRecord *r=alertRecord(&alertHistory,alertDetailId);
  if(!r){experienceText("tTitle","Registro indisponivel.",0);return;}
  experienceText("tTitle",ALERT_DEFS[r->rule].name,0,r->severity==2?63488:65504);
  experienceText("tD0",String(r->severity==2?"Critico":"Atencao")+(r->active?" / ATIVO":" / encerrado"),1);
  experienceText("tD1",alertValue(r->rule,r->peak)+" / limite "+alertValue(r->rule,r->limit),2);
  experienceText("tD2","Sessao "+String(r->session)+" / "+driveDuration(r->at),3,38066);
  experienceText("tD3",driveDuration(r->duration)+(r->uncertain?" / leitura incerta":""),4,38066);
  experienceText("tD4",r->reason==3?"Interrompido por reinicio":r->reason==2?"Encerrado por pausa/troca":r->active?(r->ack?"Reconhecido; condicao persiste.":"Aguardando reconhecimento."):"Condicao normalizada.",5,38066);
 }else if(activePage==30){
  uint16_t col=experienceAccent(styleDraft.accent);static const char *names[]={"LARANJA","AZUL","VERDE","BRANCO"};
  experienceText("tOwner",profileTitle(),0,col);experienceText("tS0",names[styleDraft.accent],1,col);
  experienceText("tS1",String(styleDraft.day)+"%",2);experienceText("tS2",String(styleDraft.night)+"%",3);
  experienceText("tS3",styleDraft.nightMode?"NOITE":"DIA",4,col);
  experienceText("tS4",styleDraft.compact?"SIMPLIFICADO":"NORMAL",5,col);
  experienceText("tS5",String(styleDraft.shiftRpm)+" rpm",6,col);
 }else if(activePage==31){
  uint16_t col=experienceAccent(styleDraft.accent);
  experienceText("tPreview","PREVIA / VALORES ILUSTRATIVOS",0,col);
  experienceText("tPreviewNote",styleDraft.compact?"SIMPLIFICADO / unidades sem icones":"NORMAL / detalhes visuais ativos",5,38066);
  experienceText("tP0","3620",1);experienceText("tP1","68",2);
  experienceText("tU0","rpm",3,col);experienceText("tU1","km/h",4,col);
  if(!previewDecorated){command("draw 12,106,236,227,"+String(col));command("draw 244,106,468,227,"+String(col));previewDecorated=true;}
 }else if(activePage==32){
  unsigned ids[SIGNAL_COUNT];unsigned n=experienceList(&styleDraft,selectedSignals,ids),pages=max(1U,(n+5)/6);if(orderPage>=pages)orderPage=pages-1;
  experienceText("tPage",String(orderPage+1)+" / "+String(pages),0,38066);
  for(unsigned row=0;row<6;++row){unsigned at=orderPage*6+row;String name="tO"+String(row);experienceText(name.c_str(),at<n?String(at+1)+". "+SHORT_LABELS[ids[at]]:"---",1+row,at<n&&(int)ids[at]==orderSelected?experienceAccent(styleDraft.accent):65535);}
 }
 experienceDrawAt=millis();
}
bool handleExperience(const String &line){
 if(!hmiV12)return false;
 if(line=="UI:ALERTS"){alertConfigPage=0;navigate("alertas",26);return true;}
 if(line=="UI:ALERTCENTER"){if(activePage<28||activePage>29)alertReturn=activePage>=0?activePage:0;alertListPage=0;alertHistoryTab=false;navigate("avisos",28);return true;}
 if(line=="UI:APPEARANCE"){styleDraft=currentExperience();styleEditing=true;experienceHint="";navigate("aparencia",30);return true;}
 if(line.startsWith("ALERT:")){
  if(line=="ALERT:BACK"){navigate(UI_PAGES[uiRoute(alertReturn,dataSession())],uiRoute(alertReturn,dataSession()));return true;}
  if(line=="ALERT:TAB"){alertHistoryTab=!alertHistoryTab;alertListPage=0;navigate("avisos",28);return true;}
  if(line=="ALERT:NEXT"){if(activePage==26){alertConfigPage=1-alertConfigPage;navigate("alertas",26);}else{unsigned n=alertHistoryTab?alertHistory.count:alertActiveCount(&alertRuntime);alertListPage=(alertListPage+1)%max(1U,(n+2)/3);navigate("avisos",28);}return true;}
  if(line=="ALERT:ACK"){int rule=-1;if(activePage==29){auto *r=alertRecord(&alertHistory,alertDetailId);if(r&&r->active)rule=r->rule;else return true;}alertAcknowledge(&alertRuntime,&alertHistory,rule);alertHistoryDirty=true;dirty=true;return true;}
  if(line.startsWith("ALERT:EDIT:")&&activePage==26){String x=line.substring(11);int row=x.toInt();if(x==String(row)&&row>=0&&row<4){alertEditing=alertConfigPage*4+row;alertDraft=currentExperience().alerts[alertEditing];experienceHint="";navigate("alertcfg",27);}return true;}
  if(line.startsWith("ALERT:ROW:")&&activePage==28){
   String x=line.substring(10);int row=x.toInt();if(x!=String(row)||row<0||row>2)return true;
   unsigned at=alertListPage*3+row;alertDetailId=0;
   if(alertHistoryTab){if(at<alertHistory.count)alertDetailId=alertHistory.rows[at].id;}
   else{unsigned n=0;for(unsigned i=0;i<ALERT_COUNT;++i)if(alertRuntime.states[i].active&&n++==at){alertDetailId=alertRuntime.states[i].recordId;break;}}
   if(alertDetailId)navigate("aviso",29);return true;
  }
  if(activePage!=27)return true;
  if(line=="ALERT:ENABLE")alertDraft.enabled=!alertDraft.enabled;
  else if(line=="ALERT:LEVEL")alertDraft.severity=3-alertDraft.severity;
  else if(line.startsWith("ALERT:STEP:")){String x=line.substring(11);int step=x.toInt();if(x==String(step)&&(step==1||step==-1||step==10||step==-10)){auto &d=ALERT_DEFS[alertEditing];alertDraft.limit=max(d.min,min(d.max,alertDraft.limit+step*d.step));}}
  else if(line=="ALERT:SAVE"){
   AlertRule rules[ALERT_COUNT];memcpy(rules,currentExperience().alerts,sizeof(rules));rules[alertEditing]=alertDraft;
   if(!alertRulesValid(rules)){experienceHint="Minimo de tensao deve ser menor que maximo.";dirty=true;return true;}
   alertFinish(&alertRuntime,&alertHistory,alertEditing,millis(),2);alertHistoryDirty=true;currentExperience().alerts[alertEditing]=alertDraft;saveExperience();navigate("alertas",26);return true;
  }else if(line=="ALERT:SIMULATE"){
   if(!demoActive)experienceHint="Ative Ajustes > Modo teste primeiro.";
   else if(!currentExperience().alerts[alertEditing].enabled)experienceHint="Salve este alerta ativado antes de testar.";
   else{demoFaultRule=alertEditing;demoFaultUntil=millis()+max(12000UL,(unsigned long)currentExperience().alerts[alertEditing].limit*1000UL*(alertEditing==7)+5000UL);experienceHint="Simulacao iniciada; toque no aviso do cabecalho.";}
  }
  dirty=true;return true;
 }
 if(line.startsWith("STYLE:")){
  if(!styleEditing||activePage<30||activePage>32)return true;
  if(line=="STYLE:CANCEL"){styleEditing=false;navigate("ajustes",18);return true;}
  if(line=="STYLE:BACK"){navigate("aparencia",30);return true;}
  if(line=="STYLE:PREVIEW"){navigate("previa",31);return true;}
  if(line=="STYLE:RESET"){experienceAppearanceDefaults(&styleDraft);navigate("previa",31);return true;}
  if(line=="STYLE:ORDER"){orderPage=0;unsigned ids[SIGNAL_COUNT];unsigned n=experienceList(&styleDraft,selectedSignals,ids);orderSelected=n?ids[0]:-1;navigate("ordem",32);return true;}
  if(line=="STYLE:SAVE"){if(experienceEntryValid(&styleDraft)){currentExperience()=styleDraft;saveExperience();styleEditing=false;styleAppliedBrightness=-1;shiftShown=-1;shiftLevelShown=0;navigate("ajustes",18);}return true;}
  if(activePage==30){
   if(line=="STYLE:COLOR"){styleDraft.accent=(styleDraft.accent+1)%4;navigate("aparencia",30);return true;}
   else if(line=="STYLE:MODE")styleDraft.nightMode=!styleDraft.nightMode;
   else if(line=="STYLE:DENSITY")styleDraft.compact=!styleDraft.compact;
   else if(line=="STYLE:DAY:+")styleDraft.day=min(100,(int)styleDraft.day+10);
   else if(line=="STYLE:DAY:-")styleDraft.day=max(10,(int)styleDraft.day-10);
   else if(line=="STYLE:NIGHT:+")styleDraft.night=min(100,(int)styleDraft.night+10);
   else if(line=="STYLE:NIGHT:-")styleDraft.night=max(10,(int)styleDraft.night-10);
   else if(line=="STYLE:RPM:+")styleDraft.shiftRpm=min(12000,(int)styleDraft.shiftRpm+500);
   else if(line=="STYLE:RPM:-")styleDraft.shiftRpm=max(2000,(int)styleDraft.shiftRpm-500);
  }else if(activePage==32){
   if(line=="STYLE:PAGE"){orderPage=1-orderPage;navigate("ordem",32);return true;}
   if(line.startsWith("STYLE:ROW:")){String x=line.substring(10);int row=x.toInt();unsigned ids[SIGNAL_COUNT],n=experienceList(&styleDraft,selectedSignals,ids),at=orderPage*6+row;if(x==String(row)&&row>=0&&row<6&&at<n)orderSelected=ids[at];}
   else if(line=="STYLE:UP"||line=="STYLE:DOWN"){experienceMove(&styleDraft,selectedSignals,orderSelected,line=="STYLE:UP"?-1:1);unsigned ids[SIGNAL_COUNT],n=experienceList(&styleDraft,selectedSignals,ids);for(unsigned i=0;i<n;++i)if((int)ids[i]==orderSelected)orderPage=i/6;}
  }
  experienceChrome=false;previewDecorated=false;dirty=true;return true;
 }
 return false;
}
