#pragma once
// Telas adicionais do EPROJECTS DRIVE. Chamado no loop principal; leitura segue em tarefa separada.
String profileDraft="",profileHint="",profileNameHint="";
ProfileStore profileStore={};
TripHistory trips={};
int activeProfile=-1,profileSelected=0,profilePage=0,profileEditing=-1,tripSelected=-1;
unsigned tripPage=0;bool profileNew=false,tripDirty=false;
uint32_t tripSavedAt=0,driveDrawAt=0,deleteUntil=0,tripSelectedId=0;
void driveText(const char *name,const String &value,unsigned slot){
 if(slot<24&&driveShown[slot]!=value){text(name,value,62);driveShown[slot]=value;}
}
String driveDuration(uint32_t ms){
 uint32_t seconds=ms/1000;char b[24];snprintf(b,sizeof(b),"%lu:%02lu:%02lu",(unsigned long)(seconds/3600),(unsigned long)(seconds/60%60),(unsigned long)(seconds%60));return b;
}
String driveNumber(double value,unsigned decimals=2){String s(value,decimals);s.replace('.',',');return s;}
void saveProfiles(){
 profilesSeal(&profileStore);
 if(preferences.putBytes("profiles_v1",&profileStore,sizeof(profileStore))!=sizeof(profileStore))diagnosticLog.write("ERRO","Falha salvando perfis.");
 preferences.putInt("profile_id",activeProfile);
}
void saveTrips(){
 if(demoActive){tripDirty=false;return;}
 tripSeal(&trips);
 if(preferences.putBytes("trips_v1",&trips.store,sizeof(trips.store))!=sizeof(trips.store))diagnosticLog.write("ERRO","Falha salvando viagens.");
 else{tripSavedAt=millis();tripDirty=false;}
}
void loadDrive(){
 profilesInit(&profileStore);ProfileStore saved;
 if(preferences.getBytesLength("profiles_v1")==sizeof(saved)){
  preferences.getBytes("profiles_v1",&saved,sizeof(saved));if(profilesValid(&saved))profileStore=saved;
 }
 if(!profileStore.slots[0].name[0]){
  bool any=false;for(auto &p:profileStore.slots)if(p.name[0])any=true;
  if(!any)profileSave(&profileStore,0,"MEU PAINEL",selectedSignals);
 }
 activeProfile=preferences.getInt("profile_id",0);
 if(activeProfile<0||activeProfile>=PROFILE_MAX||!profileStore.slots[activeProfile].name[0]||profileStore.slots[activeProfile].mask!=selectedSignals)activeProfile=-1;
 tripInit(&trips);TripStore history;
 if(preferences.getBytesLength("trips_v1")==sizeof(history)){
  preferences.getBytes("trips_v1",&history,sizeof(history));
  if(tripLoad(&trips,&history)&&history.pending.speedSamples)tripDirty=true;
 }
}
String profileTitle(){return activeProfile>=0?String(profileStore.slots[activeProfile].name):"Painel livre";}
const char *driveProtocol(unsigned n){
 switch(n){case 1:return "J1850 PWM";case 2:return "J1850 VPW";case 3:return "ISO 9141";case 4:case 5:return "ISO 14230";
 case 6:return "CAN 11b / 500k";case 7:return "CAN 29b / 500k";case 8:return "CAN 11b / 250k";case 9:return "CAN 29b / 250k";default:return "Aguardando OBD";}
}
void renderDrive(){
 if(activePage==20){
  driveText("tVersion",PRODUCT_VERSION,0);driveText("tSys0",String(PRODUCT_VERSION)+" / "+(hmiV12?PRODUCT_UI_LABEL:"incompativel"),1);
  driveText("tSys1",demoActive?"SIMULADO / sem adaptador real":linkUp?peerName:"Desconectado",2);driveText("tSys2",demoActive?"SIMULACAO":driveProtocol(obd.protocol()),3);
  driveText("tSys3",demoActive?String(speedPeriod)+" ms / dados simulados":obdReading?String(obd.responseMs())+" ms / "+String(obd.failures())+" falhas":"Leitura pausada",4);
  driveText("tSys4",driveDuration(millis()),5);DtcLibraryUi::systemButton();
 }else if(activePage==21){
  driveText("tProfilePage",String(profilePage+1)+" / 2",0);
  for(int row=0;row<3;++row){
   int i=profilePage*3+row;auto &p=profileStore.slots[i];String n="tP"+String(row);
   driveText(n.c_str(),p.name[0]?String(p.name):"Espaco livre",1+row*3);
   n="tPM"+String(row);driveText(n.c_str(),p.name[0]?String(signalCount(p.mask))+" indicadores":"Salve um novo painel",2+row*3);
   n="tPF"+String(row);driveText(n.c_str(),i==activeProfile?"EM USO":i==profileSelected?"SELECIONADO":"",3+row*3);
   unsigned y=80+row*47;command("draw 12,"+String(y)+",468,"+String(y+41)+","+String(i==profileSelected?themeAccent():UI_LINE));
  }
  driveText("tProfileHint",profileHint.length()?profileHint:"Escolher indicadores",12);
 }else if(activePage==22){
  driveText("tName",profileDraft,0);driveText("tNameHint",profileNameHint.length()?profileNameHint:"Ate 16 letras e numeros.",1);
 }else if(activePage==23){
  String current=trips.active?driveNumber(trips.current.distanceMm/1000000.0)+" km / "+driveDuration(trips.current.observedMs):trips.hold?"Viagem salva. Toque NOVA.":"Aguardando velocidade OBD";
  driveText("tTripCurrent",current,0);driveText("tTripAction",trips.active?"Salvar":"Nova",1);
  for(unsigned row=0;row<3;++row){
   unsigned index=tripPage*3+row;String label="---";
   if(index<trips.store.count){auto &v=trips.store.rows[index];label="#"+String(v.id)+"  "+driveNumber(v.distanceMm/1000000.0)+" km  /  "+driveDuration(v.observedMs)+(v.interrupted?"  *":"");}
   String name="tTrip"+String(row);driveText(name.c_str(),label,2+row);
  }
  driveText("tTripHint","Pagina "+String(tripPage+1)+" / "+String(max(1U,(unsigned)(trips.store.count+2)/3))+"  -  distancia OBD estimada",6);
 }else if(activePage==24){
  const TripRecord *v=tripSelected<0?(trips.active?&trips.current:nullptr):nullptr;
  if(tripSelected>=0)for(unsigned i=0;i<trips.store.count;++i)if(trips.store.rows[i].id==tripSelectedId){v=&trips.store.rows[i];break;}
  if(!v){driveText("tTripTitle","Nenhuma viagem selecionada.",0);return;}
  driveText("tTripTitle",String(tripSelected<0?"ATUAL / ":"VIAGEM #")+String(v->id)+(v->interrupted?" / PARCIAL":""),0);
  driveText("tDetail0",driveNumber(v->distanceMm/1000000.0)+" km / "+driveDuration(v->observedMs),1);
  String avg=v->observedMs?driveNumber(v->distanceMm*3.6/v->observedMs,1):"---";
  driveText("tDetail1",avg+" / "+String(v->maxSpeed)+" km/h",2);
  driveText("tDetail2",(v->maxRpm?String(v->maxRpm):"---")+" / "+(v->hasCoolant?String(v->maxCoolant)+" C":"---"),3);
  driveText("tDetail3",String(v->speedSamples)+" amostras / "+driveDuration(v->movingMs)+" em movimento",4);
  driveText("tDetail4",String(v->maxGapMs)+" ms"+(v->maxGapMs>TRIP_GAP_MS?" / lacunas excluidas":""),5);
 }else if(activePage==25){
  driveText("tDemoState",demoActive?"ATIVO / CONEXAO SIMULADA":demoRequested?"Aguardando o radio parar...":"Desativado",0);
  driveText("tDemoNote","Nao grava viagens nem recordes ficticios.",1);
  driveText("tDemoMetric",demoActive?"Velocidade simulada: "+String(demo.speed)+" km/h":statusText,2);
  driveText("tDemoAction",demoActive||demoRequested?"Desativar":"Ativar teste",3);
 }
 driveDrawAt=millis();
}
bool handleDrive(const String &line){
 if(!hmiV12)return false;
 if(line=="UI:SYSTEM"){navigate("sistema",20);return true;}
 if(line=="UI:PROFILES"){profilePage=0;profileHint="";profileSelected=activeProfile>=0?activeProfile:0;profilePage=profileSelected/3;navigate("perfis",21);return true;}
 if(line=="UI:TRIPS"){tripPage=0;navigate("viagens",23);return true;}
 if(line.startsWith("PROFILE:")){
  if(activePage!=21&&activePage!=22)return true;
  if(line=="PROFILE:CANCEL"){deleteUntil=0;navigate("perfis",21);return true;}
  if(activePage==21){
   if(line=="PROFILE:PREV"||line=="PROFILE:NEXT"){profilePage=1-profilePage;profileHint="";navigate("perfis",21);}
   else if(line.startsWith("PROFILE:SELECT:")){
    String s=line.substring(15);int row=s.toInt();if(s==String(row)&&row>=0&&row<3){profileSelected=profilePage*3+row;profileHint="";dirty=true;}
   }else if(line=="PROFILE:USE"){
    auto &p=profileStore.slots[profileSelected];
    if(!p.name[0]){profileHint="Selecione um perfil salvo.";dirty=true;return true;}
    selectedSignals=panelMask(p.mask);activeProfile=profileSelected;obd.setSelection(selectedSignals);persistSelection();saveProfiles();panelPage=0;
    if(dataSession())showPanel();else{profileHint="Perfil aplicado. Conecte seu OBD.";dirty=true;}
   }else if(line=="PROFILE:NEW"){
    int slot=-1;for(int i=0;i<PROFILE_MAX;++i)if(!profileStore.slots[i].name[0]){slot=i;break;}
    if(slot<0){profileHint="Seis perfis salvos. Exclua um.";dirty=true;return true;}
    profileEditing=slot;profileNew=true;profileDraft="";profileNameHint="";deleteUntil=0;navigate("nome",22);
   }else if(line=="PROFILE:RENAME"){
    if(!profileStore.slots[profileSelected].name[0]){profileHint="Selecione um perfil salvo.";dirty=true;return true;}
    profileEditing=profileSelected;profileNew=false;profileDraft=profileStore.slots[profileSelected].name;profileNameHint="";deleteUntil=0;navigate("nome",22);
   }
  }else if(profileEditing>=0&&profileEditing<PROFILE_MAX){
   if(line.startsWith("PROFILE:CHAR:")&&line.length()==14){
    char c=line[13];if(((c>='A'&&c<='Z')||(c>='0'&&c<='9'))&&profileDraft.length()<PROFILE_NAME_MAX)profileDraft+=c;
    deleteUntil=0;profileNameHint="";
   }else if(line=="PROFILE:SPACE"){if(profileDraft.length()<PROFILE_NAME_MAX)profileDraft+=" ";deleteUntil=0;}
   else if(line=="PROFILE:BACK"){if(profileDraft.length())profileDraft.remove(profileDraft.length()-1);deleteUntil=0;}
   else if(line=="PROFILE:SAVE"){
    uint32_t mask=profileNew?selectedSignals:profileStore.slots[profileEditing].mask;
    if(profileSave(&profileStore,profileEditing,profileDraft.c_str(),mask)){
     if(profileNew){cloneExperience(activeProfile>=0?activeProfile:EXPERIENCE_FREE,profileEditing);activeProfile=profileEditing;}
     saveProfiles();profileSelected=profileEditing;profilePage=profileEditing/3;profileHint="Perfil salvo.";deleteUntil=0;navigate("perfis",21);
    }else profileNameHint="Nome vazio, repetido ou invalido.";
   }else if(line=="PROFILE:DELETE"){
    if(profileNew){profileNameHint="Este perfil ainda nao foi salvo.";}
    else if(deleteUntil&&static_cast<int32_t>(deleteUntil-millis())>0){
     resetExperienceSlot(profileEditing);memset(&profileStore.slots[profileEditing],0,sizeof(PanelProfile));if(activeProfile==profileEditing)activeProfile=-1;
     saveProfiles();profileHint="Perfil excluido.";deleteUntil=0;navigate("perfis",21);
    }else{deleteUntil=millis()+4000;profileNameHint="Toque EXCLUIR para confirmar.";}
   }
   dirty=true;
  }
  return true;
 }
 if(line.startsWith("TRIP:")){
  if(activePage!=23&&activePage!=24)return true;
  if(line=="TRIP:CURRENT"){tripSelected=-1;navigate("viagem",24);}
  else if(line=="TRIP:NEXT"){unsigned pages=max(1U,(unsigned)(trips.store.count+2)/3);tripPage=(tripPage+1)%pages;navigate("viagens",23);}
  else if(line.startsWith("TRIP:SELECT:")){
   String s=line.substring(12);int row=s.toInt();unsigned index=tripPage*3+row;
   if(s==String(row)&&row>=0&&row<3&&index<trips.store.count){tripSelected=index;tripSelectedId=trips.store.rows[index].id;navigate("viagem",24);}
  }else if(line=="TRIP:TOGGLE"){
   if(trips.active)tripFinish(&trips,0);else tripStart(&trips);
   tripDirty=true;tripPage=0;
   if(!racing.running&&!racing.rolling)saveTrips();dirty=true;
  }
  return true;
 }
 return false;
}
