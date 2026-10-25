#pragma once
enum {FN_TANK,FN_PRICE,FN_REFERENCE,FN_ODOMETER,FN_TODAY,FN_LASTKM,FN_INTERVALKM,FN_LASTDATE,FN_MONTHS,FN_REMINDKM,FN_REMINDDAYS};
static const char *SERVICE_STATES[]={"DESATIVADO","CONFERIR DADOS","EM DIA","PROXIMO","VENCIDO"};
String fleetFixed(uint64_t value,unsigned decimals){
 uint64_t base=1;for(unsigned i=0;i<decimals;++i)base*=10;char b[40];if(!decimals)snprintf(b,sizeof(b),"%llu",(unsigned long long)value);
 else snprintf(b,sizeof(b),"%llu,%0*llu",(unsigned long long)(value/base),(int)decimals,(unsigned long long)(value%base));return b;
}
String fleetDateText(uint32_t day){
 FleetDate d=fleetDate(day);if(!d.year)return "---";char b[16];snprintf(b,sizeof(b),"%02u/%02u/%04u",d.day,d.month,d.year);return b;
}
String fleetDateDigits(uint32_t day){FleetDate d=fleetDate(day);if(!d.year)return "";char b[12];snprintf(b,sizeof(b),"%02u%02u%04u",d.day,d.month,d.year);return b;}
uint32_t fleetWatchMask(){return economyStore.config.enabled?((1UL<<1)|(1UL<<11)|(1UL<<27)):0;}
void saveFleet(){
 if(fleetDemo)return;
 economyStore.totals=economy.totals;economySeal(&economyStore);
 agendaStore.day=vehicleClock.day;agendaSeal(&agendaStore);
 bool ok=preferences.putBytes("economy_v1",&economyStore,sizeof(economyStore))==sizeof(economyStore);
 ok=(preferences.putBytes("agenda_v1",&agendaStore,sizeof(agendaStore))==sizeof(agendaStore))&&ok;
 if(ok){fleetSavedAt=millis();fleetDirty=false;}else diagnosticLog.write("ERRO","Falha salvando economia/agenda.");
}
void loadFleet(){
 economyInit(&economyStore);EconomyStore e;
 if(preferences.getBytesLength("economy_v1")==sizeof(e)){preferences.getBytes("economy_v1",&e,sizeof(e));if(economyValid(&e))economyStore=e;}
 economyRuntime(&economy,&economyStore.totals);agendaInit(&agendaStore);AgendaStore a;
 if(preferences.getBytesLength("agenda_v1")==sizeof(a)){preferences.getBytes("agenda_v1",&a,sizeof(a));if(agendaValid(&a))agendaStore=a;}
 vehicleClock={};vehicleClock.day=agendaStore.day;vehicleClock.lastTick=millis();agendaRuntime={};fleetSavedAt=millis();
 // A data e o odômetro salvos são sugestões, não confirmação do período sem energia.
}
unsigned fleetReminderCount(unsigned *worst=nullptr){
 unsigned count=0,top=SERVICE_OFF;
 for(unsigned i=0;i<SERVICE_MAX;++i){auto s=serviceStatus(&agendaStore.items[i],&agendaStore,&agendaRuntime,&vehicleClock);if(s.state>=SERVICE_SOON){++count;if(s.state>top)top=s.state;}}
 if(worst)*worst=top;return count;
}
bool fleetHeader(String &caption,uint16_t &color){
 unsigned worst=0,n=fleetReminderCount(&worst);if(!n)return false;caption=String("REVISAO: ")+String(n);color=worst==SERVICE_DUE?63488:65504;return true;
}
void serviceFleet(){
 uint32_t now=millis();if(now-fleetTickAt<100)return;fleetTickAt=now;
 if(demoActive.load()!=fleetDemo){
  if(demoActive){
   saveFleet();realEconomyStore=economyStore;realEconomy=economy;realAgendaStore=agendaStore;realAgendaRuntime=agendaRuntime;realVehicleClock=vehicleClock;
   fleetDemo=true;economyStore.totals={};economyRuntime(&economy,nullptr);economyStore.config.enabled=1;
   if(!economyStore.config.tankMl)economyStore.config.tankMl=60000;
   if(!economyStore.config.priceCents)economyStore.config.priceCents=599;
   if(!economyStore.config.referenceKmLCenti)economyStore.config.referenceKmLCenti=1000;
   agendaStore.odometerMm=12345000000ULL;agendaStore.hasOdometer=1;agendaRuntime={};agendaRuntime.odometerConfirmed=1;
   uint32_t day;fleetDay(2026,1,1,&day);fleetClockConfirm(&vehicleClock,day,now);agendaStore.day=day;agendaStore.hasDate=1;
   bool any=false;for(auto &i:agendaStore.items)if(i.intervalKm||i.intervalMonths)any=true;
   if(!any){auto &i=agendaStore.items[0];i.lastKm=10000;i.intervalKm=10000;i.hasKm=i.hasDate=1;fleetDay(2025,1,1,&i.lastDay);i.intervalMonths=12;
    auto &j=agendaStore.items[1];j.lastKm=10000;j.intervalKm=2500;j.hasKm=1;}
  }else{
   economyStore=realEconomyStore;economy=realEconomy;economyPause(&economy);
   agendaStore=realAgendaStore;agendaRuntime=realAgendaRuntime;agendaRuntime.previous=0;vehicleClock=realVehicleClock;fleetDemo=false;
  }
  fleetDirty=false;if(!fleetDemo&&agendaStore.day!=vehicleClock.day){agendaStore.day=vehicleClock.day;fleetDirty=true;}
  fleetSpeedAt=0;fleetHint="";dirty=true;
 }
 if(fleetDemo)fleetClockTick(&realVehicleClock,now);
 uint32_t oldDay=vehicleClock.day;fleetClockTick(&vehicleClock,now);if(oldDay!=vehicleClock.day){agendaStore.day=vehicleClock.day;fleetDirty=true;}
 if(demoRequested){economyPause(&economy);agendaRuntime.previous=0;return;}
 bool session=dataSession()&&obdReading;
 bool speedValid=session&&readings[1].valid&&now-readings[1].at<=2500;
 if(speedValid&&readings[1].at!=fleetSpeedAt){uint64_t before=agendaStore.odometerMm;agendaSpeed(&agendaStore,&agendaRuntime,(unsigned)readings[1].value,readings[1].at,true);fleetSpeedAt=readings[1].at;if(before!=agendaStore.odometerMm)fleetDirty=true;}
 else if(!speedValid)agendaRuntime.previous=0;
 uint32_t need=(1UL<<1)|(1UL<<27);
 bool flowValid=economyStore.config.enabled&&speedValid&&readings[27].valid&&((pidKnown&pidAvailable&need)==need);
 uint64_t before=economy.totals.observedMs;
 economyPair(&economy,(unsigned)readings[1].value,readings[1].at,readings[27].value,readings[27].at,now,flowValid);
 if(before!=economy.totals.observedMs)fleetDirty=true;
 if(fleetDirty&&!fleetDemo&&now-fleetSavedAt>=30000)saveFleet();
 unsigned worst=0,count=fleetReminderCount(&worst);unsigned due=count|(worst<<8);if(due!=fleetShownReminders){fleetShownReminders=due;bannerShown="";dirty=true;}
 if(activePage>=33&&now-fleetDrawAt>500)dirty=true;
}
void fleetRow(unsigned row,const String &label,const String &value,uint16_t color=65535){
 String a="tFL"+String(row),b="tFV"+String(row);experienceText(a.c_str(),label,2+row*2,38066);experienceText(b.c_str(),value,3+row*2,color);
}
void fleetFooter(const String &a,const String &b,const String &c){
 experienceText("tFF0",a,12);experienceText("tFF1",b,13);experienceText("tFF2",c,14,UI_BG);
}
bool fleetLive(unsigned signal,uint32_t maxAge=2500){
 return dataSession()&&obdReading&&readings[signal].valid&&millis()-readings[signal].at<=maxAge&&(pidKnown&(1UL<<signal))&&(pidAvailable&(1UL<<signal));
}
String fleetInputDisplay(){
 if(fleetNumDate){String out;for(unsigned i=0;i<fleetInput.length();++i){if(i==2||i==4)out+="/";out+=fleetInput[i];}return out;}
 return fleetInput;
}
void renderFleet(){
 uint16_t accent=experienceAccent(currentExperience().accent);String title,note;
 if(activePage==33){
  title="Economia e autonomia";uint32_t average=0;bool observed=economyAverage(&economy,&average);bool reference=false;
  if(!observed&&economyStore.config.referenceKmLCenti){average=economyStore.config.referenceKmLCenti;reference=true;}
  String instant="Aguardando dados";
  if((pidKnown&(1UL<<27))&&!(pidAvailable&(1UL<<27)))instant="SEM PID DE VAZAO";
  else if(!economyStore.config.enabled)instant="Coleta desativada";
  else if(fleetLive(1)&&fleetLive(27)&&economyFresh(readings[1].at,readings[27].at,millis())){
   if(readings[1].value==0)instant=fleetFixed(readings[27].value,2)+" L/h (parado)";
   else if(!readings[27].value)instant="SEM FLUXO";
   else{uint32_t n;if(economyInstant(readings[1].value,readings[27].value,economyStore.config.unit,&n))instant=fleetFixed(n,2)+(economyStore.config.unit?" L/100km":" km/L");}
  }
  fleetRow(0,"Instantaneo",instant);
  String avg=average?(economyStore.config.unit?fleetFixed(1000000UL/average,2)+" L/100km":fleetFixed(average,2)+" km/L"):"Dados insuficientes";
  fleetRow(1,"Media",avg+(reference?" (ref.)":""),average?accent:38066);
  fleetRow(2,"Volume observado",fleetFixed(economy.totals.fuelUl/1000,3)+" L");
  uint32_t cost=0;fleetRow(3,"Custo por km",economyCost(&economyStore.config,average,&cost)?"R$ "+fleetFixed(cost,4)+"/km":economyStore.config.priceCents?"Sem media":"Informe preco");
  uint32_t km=0,ml=0;bool range=fleetLive(11,30000)&&economyRange(&economyStore.config,readings[11].value,average,&km,&ml);
  fleetRow(4,"Autonomia estim.",range?"~"+String(km)+" km / "+fleetFixed(ml/100,1)+" L":"Dados insuficientes",range?accent:38066);
  note=range?(reference?"Autonomia usa media informada.":"Media de trechos com vazao e velocidade validas."):!economyStore.config.tankMl?"Configure a capacidade do tanque.":!fleetLive(11,30000)?"Nivel do tanque indisponivel/vencido.":"Informe uma media ou aguarde amostras.";
  fleetFooter("Menu","Configurar","Manutencao");
 }else if(activePage==34){
  title="Configurar economia";
  fleetRow(0,"Tanque",ecoDraft.tankMl?fleetFixed(ecoDraft.tankMl/100,1)+" L":"Nao informado");
  fleetRow(1,"Preco por litro",ecoDraft.priceCents?"R$ "+fleetFixed(ecoDraft.priceCents,2):"Nao informado");
  fleetRow(2,"Unidade",ecoDraft.unit?"L/100 km":"km/L",accent);
  fleetRow(3,"Media referencia",ecoDraft.referenceKmLCenti?fleetFixed(ecoDraft.referenceKmLCenti,2)+" km/L":"Desativada");
  fleetRow(4,"Coleta OBD",ecoDraft.enabled?"ATIVA":"DESATIVADA",ecoDraft.enabled?2016:38066);
  note=fleetHint.length()?fleetHint:"Toque nos campos. Salvar confirma os ajustes.";fleetFooter("Cancelar","Zerar media","Salvar");
 }else if(activePage==35){
  title=String("Agenda / pagina ")+String(servicePage+1)+" de 2";
  fleetRow(0,"Odometro estim.",agendaStore.hasOdometer?String("~")+String((unsigned long)(agendaStore.odometerMm/1000000))+" km"+(agendaRuntime.odometerConfirmed?"":" / conferir"):"Informar quilometragem",accent);
  for(unsigned row=0;row<4;++row){unsigned id=servicePage*4+row;auto st=serviceStatus(&agendaStore.items[id],&agendaStore,&agendaRuntime,&vehicleClock);
   fleetRow(row+1,agendaStore.items[id].name,SERVICE_STATES[st.state],st.state==SERVICE_DUE?63488:st.state==SERVICE_SOON?65504:st.state==SERVICE_OK?2016:38066);}
  note=fleetHint.length()?fleetHint:!vehicleClock.confirmed?"Confirme data/KM em Veiculo a cada partida.":"Toque no servico para consultar ou registrar.";fleetFooter("Voltar","Veiculo","Mais");
 }else if(activePage==36){
  auto &i=agendaStore.items[serviceSelected];auto st=serviceStatus(&i,&agendaStore,&agendaRuntime,&vehicleClock);title=i.name;
  fleetRow(0,"Ultima revisao km",i.hasKm?String(i.lastKm)+" km":"Nao informada");
  fleetRow(1,"Ultima data",i.hasDate?fleetDateText(i.lastDay):"Nao informada");
  fleetRow(2,"Proxima km",i.intervalKm&&i.hasKm?String((unsigned long)(i.lastKm+i.intervalKm))+" km":"Desativado/sem registro");
  fleetRow(3,"Proxima data",i.intervalMonths&&i.hasDate?fleetDateText(st.dateKnown?st.nextDay:([&](){uint32_t d=36525;fleetAddMonths(i.lastDay,i.intervalMonths,&d);return d;})()):"Desativado/sem registro");
  fleetRow(4,"Situacao",SERVICE_STATES[st.state],st.state==SERVICE_DUE?63488:st.state==SERVICE_SOON?65504:38066);
  note=fleetHint.length()?fleetHint:st.kmKnown?"Distancia restante: "+String((long)st.kmLeft)+" km":st.dateKnown?"Prazo restante: "+String(st.daysLeft)+" dias":"Configure os intervalos e confirme data/KM.";
  fleetFooter("Voltar","Editar","Registrar");
 }else if(activePage==37){
  title="Editar servico";
  fleetRow(0,"Nome",serviceDraft.name,accent);
  fleetRow(1,"Ultimo km",serviceDraft.hasKm?String(serviceDraft.lastKm):"Nao informado");
  fleetRow(2,"Intervalo km",serviceDraft.intervalKm?String(serviceDraft.intervalKm)+" km":"Desativado");
  fleetRow(3,"Ultima data",serviceDraft.hasDate?fleetDateText(serviceDraft.lastDay):"Nao informada");
  fleetRow(4,"Intervalo meses",serviceDraft.intervalMonths?String(serviceDraft.intervalMonths)+" meses":"Desativado");
  note=fleetHint.length()?fleetHint:"Intervalos conforme o manual do seu veiculo.";fleetFooter("Cancelar","Desativar","Salvar");
 }else if(activePage==38){
  experienceText("tNumTitle",fleetNumTitle,0,accent);experienceText("tNumHelp",fleetNumHelp,1,38066);experienceText("tNumInput",fleetInputDisplay(),2);
  experienceText("tNumHint",fleetHint,3,38066);experienceText("tNumComma",fleetNumDecimals?",":"",4);fleetDrawAt=millis();return;
 }else if(activePage==39){
  title="Dados do veiculo";
  fleetRow(0,"Data atual",agendaStore.hasDate?fleetDateText(vehicleClock.day)+(vehicleClock.confirmed?"":" / conferir"):"Nao informada",accent);
  fleetRow(1,"Odometro",agendaStore.hasOdometer?String((unsigned long)(agendaStore.odometerMm/1000000))+" km"+(agendaRuntime.odometerConfirmed?"":" / conferir"):"Nao informado");
  fleetRow(2,"Aviso antes / km",String(agendaStore.remindKm)+" km");
  fleetRow(3,"Aviso antes / dia",String(agendaStore.remindDays)+" dias");
  fleetRow(4,"Contagem parcial",dataSession()&&obdReading?"OBD observado":"Sem amostras");
  note=fleetHint.length()?fleetHint:"Confirme os valores do carro; periodo desligado nao conta.";fleetFooter("Voltar","Confirmar","Economia");
 }
 if(fleetDemo)note="MODO TESTE: dados/configuracoes temporarios.";
 experienceText("tFleetTitle",title,0,accent);experienceText("tFleetNote",note,1,38066);fleetDrawAt=millis();
}
void openFleetNumber(unsigned kind,int back){
 fleetNumKind=kind;fleetNumReturn=back;fleetInput="";fleetNumDecimals=0;fleetNumDate=false;fleetNumMax=9999999;fleetHint="";
 switch(kind){
 case FN_TANK:fleetNumTitle="Capacidade do tanque (L)";fleetNumDecimals=1;fleetNumMax=5000;fleetInput=fleetFixed(ecoDraft.tankMl/100,1);fleetNumHelp="Litros. Exemplo: 60,0. Zero = nao informado.";break;
 case FN_PRICE:fleetNumTitle="Preco por litro (R$)";fleetNumDecimals=2;fleetNumMax=100000;fleetInput=fleetFixed(ecoDraft.priceCents,2);fleetNumHelp="Preco informado. Exemplo: 5,99.";break;
 case FN_REFERENCE:fleetNumTitle="Media de referencia (km/L)";fleetNumDecimals=2;fleetNumMax=10000;fleetInput=fleetFixed(ecoDraft.referenceKmLCenti,2);fleetNumHelp="Opcional. Zero desativa a referencia manual.";break;
 case FN_ODOMETER:fleetNumTitle="Odometro atual do carro (km)";fleetInput=agendaStore.hasOdometer?String((unsigned long)(agendaStore.odometerMm/1000000)):"";fleetNumHelp="Confira o odometro do veiculo e informe o total.";break;
 case FN_TODAY:fleetNumTitle="Data atual";fleetNumDate=true;fleetInput=agendaStore.hasDate?fleetDateDigits(vehicleClock.day):"";fleetNumHelp="Digite DDMMaaaa. Exemplo: 25102026.";break;
 case FN_LASTKM:fleetNumTitle="Km da ultima manutencao";fleetInput=serviceDraft.hasKm?String(serviceDraft.lastKm):"";fleetNumHelp="Quilometragem registrada no ultimo servico.";break;
 case FN_INTERVALKM:fleetNumTitle="Intervalo da manutencao (km)";fleetNumMax=1000000;fleetInput=String(serviceDraft.intervalKm);fleetNumHelp="Conforme manual do carro. Zero desativa.";break;
 case FN_LASTDATE:fleetNumTitle="Data da ultima manutencao";fleetNumDate=true;fleetInput=serviceDraft.hasDate?fleetDateDigits(serviceDraft.lastDay):"";fleetNumHelp="Digite DDMMaaaa, com dia e mes completos.";break;
 case FN_MONTHS:fleetNumTitle="Intervalo da manutencao (meses)";fleetNumMax=120;fleetInput=String(serviceDraft.intervalMonths);fleetNumHelp="Conforme manual do carro. Zero desativa.";break;
 case FN_REMINDKM:fleetNumTitle="Avisar antes (km)";fleetNumMax=100000;fleetInput=String(agendaStore.remindKm);fleetNumHelp="Margem do lembrete. Zero = apenas no vencimento.";break;
 case FN_REMINDDAYS:fleetNumTitle="Avisar antes (dias)";fleetNumMax=365;fleetInput=String(agendaStore.remindDays);fleetNumHelp="Margem do lembrete. Zero = apenas no vencimento.";break;
 }
 fleetReplaceInput=true;navigate("numero",38);
}
bool handleFleet(const String &line){
 if(!hmiV12)return false;
 if(fleetNaming&&activePage==22&&line.startsWith("PROFILE:")){
  if(line=="PROFILE:CANCEL"){fleetNaming=false;navigate("servconfig",37);return true;}
  if(line=="PROFILE:SAVE"){char normalized[17];if(profileName(profileDraft.c_str(),normalized)){strcpy(serviceDraft.name,normalized);fleetNaming=false;navigate("servconfig",37);}else{profileNameHint="Use ate 16 letras/numeros, sem acentos.";dirty=true;}return true;}
  if(line=="PROFILE:DELETE"){profileDraft="";profileNameHint="Somente o nome em edicao foi limpo.";}
  else if(line=="PROFILE:BACK"){if(profileDraft.length())profileDraft.remove(profileDraft.length()-1);}
  else if(line=="PROFILE:SPACE"){if(profileDraft.length()<16)profileDraft+=" ";}
  else if(line.startsWith("PROFILE:CHAR:")&&line.length()==14){char c=line[13];if(((c>='A'&&c<='Z')||(c>='0'&&c<='9'))&&profileDraft.length()<16)profileDraft+=c;}
  dirty=true;return true;
 }
 if(line=="UI:ALERTCENTER"&&alertPriority(&alertRuntime,currentExperience().alerts)<0&&fleetReminderCount()){servicePage=0;navigate("manutencao",35);return true;}
 if(line=="UI:ECONOMY"){if(!economyStore.config.enabled){economyStore.config.enabled=1;saveFleet();}navigate("economia",33);return true;}
 if(line=="UI:MAINTENANCE"){servicePage=0;fleetHint="";navigate("manutencao",35);return true;}
 if(line.startsWith("NUM:")){
  if(activePage!=38)return true;
  if(line=="NUM:CANCEL"){navigate(UI_PAGES[fleetNumReturn],fleetNumReturn);return true;}
  if(line=="NUM:CLEAR"){fleetInput="";fleetReplaceInput=false;}
  else if(line=="NUM:BACK"){if(fleetInput.length())fleetInput.remove(fleetInput.length()-1);fleetReplaceInput=false;}
  else if(line.startsWith("NUM:KEY:")&&line.length()==9){char c=line[8];
   if(c==','&&fleetNumDecimals&&!fleetNumDate){if(fleetReplaceInput){fleetInput="";fleetReplaceInput=false;}if(fleetInput.indexOf(',')<0)fleetInput+=",";}
   else if(c>='0'&&c<='9'){if(fleetReplaceInput){fleetInput="";fleetReplaceInput=false;}if(fleetInput.length()<(fleetNumDate?8U:10U))fleetInput+=c;}
  }else if(line=="NUM:SAVE"){
   uint32_t value=0;bool ok=fleetNumDate?fleetParseDate(fleetInput.c_str(),&value):fleetParseNumber(fleetInput.c_str(),fleetNumDecimals,fleetNumMax,&value);
   if(!ok){fleetHint="Valor invalido ou fora da faixa.";dirty=true;return true;}
   switch(fleetNumKind){
    case FN_TANK:ecoDraft.tankMl=value*100;break;case FN_PRICE:ecoDraft.priceCents=value;break;case FN_REFERENCE:ecoDraft.referenceKmLCenti=value;break;
    case FN_ODOMETER:agendaStore.odometerMm=(uint64_t)value*1000000;agendaStore.hasOdometer=1;agendaRuntime.odometerConfirmed=1;agendaRuntime.previous=0;saveFleet();break;
    case FN_TODAY:agendaStore.day=value;agendaStore.hasDate=1;fleetClockConfirm(&vehicleClock,value,millis());saveFleet();break;
    case FN_LASTKM:serviceDraft.lastKm=value;serviceDraft.hasKm=1;break;case FN_INTERVALKM:serviceDraft.intervalKm=value;break;
    case FN_LASTDATE:serviceDraft.lastDay=value;serviceDraft.hasDate=1;break;case FN_MONTHS:serviceDraft.intervalMonths=value;break;
    case FN_REMINDKM:agendaStore.remindKm=value;saveFleet();break;case FN_REMINDDAYS:agendaStore.remindDays=value;saveFleet();break;
   }
   fleetHint="";navigate(UI_PAGES[fleetNumReturn],fleetNumReturn);return true;
  }
  dirty=true;return true;
 }
 if(!line.startsWith("FLEET:"))return false;
 if(activePage<33||activePage>39)return true;
 if(line.startsWith("FLEET:ROW:")){
  String s=line.substring(10);int row=s.toInt();if(s!=String(row)||row<0||row>4)return true;
  if(activePage==34){if(row==0)openFleetNumber(FN_TANK,34);else if(row==1)openFleetNumber(FN_PRICE,34);else if(row==2){ecoDraft.unit=!ecoDraft.unit;dirty=true;}else if(row==3)openFleetNumber(FN_REFERENCE,34);else{ecoDraft.enabled=!ecoDraft.enabled;dirty=true;}}
  else if(activePage==35){fleetHint="";if(row==0)navigate("veiculo",39);else{serviceSelected=servicePage*4+row-1;registerUntil=0;navigate("servico",36);}}
  else if(activePage==37){fleetHint="";if(row==0){profileDraft=serviceDraft.name;profileNameHint="Nome do servico; ate 16 letras/numeros.";fleetNaming=true;navigate("nome",22);}else openFleetNumber(row==1?FN_LASTKM:row==2?FN_INTERVALKM:row==3?FN_LASTDATE:FN_MONTHS,37);}
  else if(activePage==39){if(row<4)openFleetNumber(row==0?FN_TODAY:row==1?FN_ODOMETER:row==2?FN_REMINDKM:FN_REMINDDAYS,39);}
  return true;
 }
 if(line.startsWith("FLEET:FOOT:")){
  String s=line.substring(11);int index=s.toInt();if(s!=String(index)||index<0||index>2)return true;
  if(activePage==33){if(!index)navigate(dataSession()?"menu":"ajustes",dataSession()?11:18);else if(index==1){ecoDraft=economyStore.config;fleetHint="";navigate("ecoconfig",34);}else navigate("manutencao",35);}
  else if(activePage==34){
   if(!index)navigate("economia",33);
   else if(index==1){if(resetEconomyUntil&&static_cast<int32_t>(resetEconomyUntil-millis())>0){economyRuntime(&economy,nullptr);fleetDirty=true;saveFleet();resetEconomyUntil=0;fleetHint="Media/volume zerados; agenda preservada.";}else{resetEconomyUntil=millis()+4000;fleetHint="Toque ZERAR MEDIA outra vez para confirmar.";}dirty=true;}
   else if(economyConfigValid(&ecoDraft)){economyStore.config=ecoDraft;economyPause(&economy);saveFleet();navigate("economia",33);}
  }else if(activePage==35){if(!index)navigate(dataSession()?"menu":"ajustes",dataSession()?11:18);else if(index==1){fleetHint="";navigate("veiculo",39);}else{servicePage=1-servicePage;navigate("manutencao",35);}}
  else if(activePage==36){
   if(!index)navigate("manutencao",35);
   else if(index==1){serviceDraft=agendaStore.items[serviceSelected];fleetHint="";navigate("servconfig",37);}
   else if(registerUntil&&static_cast<int32_t>(registerUntil-millis())>0){
    if(serviceRecord(&agendaStore.items[serviceSelected],&agendaStore,&agendaRuntime,&vehicleClock)){saveFleet();registerUntil=0;fleetHint="Servico registrado com data/KM confirmados.";}
    else fleetHint="Confirme data e odometro em VEICULO.";dirty=true;
   }else{registerUntil=millis()+4000;fleetHint="Toque REGISTRAR outra vez para confirmar.";dirty=true;}
  }else if(activePage==37){
   if(!index)navigate("servico",36);
   else if(index==1){serviceDraft.intervalKm=serviceDraft.intervalMonths=0;fleetHint="Desativado no rascunho; toque Salvar.";dirty=true;}
   else{
    if(!serviceItemValid(&serviceDraft)){fleetHint="Nome/data/intervalo invalidos.";dirty=true;return true;}
    if((serviceDraft.hasDate&&vehicleClock.confirmed&&serviceDraft.lastDay>vehicleClock.day)||(serviceDraft.hasKm&&agendaRuntime.odometerConfirmed&&serviceDraft.lastKm>agendaStore.odometerMm/1000000)){fleetHint="Ultimo servico nao pode estar no futuro.";dirty=true;return true;}
    agendaStore.items[serviceSelected]=serviceDraft;saveFleet();fleetHint="";navigate("servico",36);
   }
  }else if(activePage==39){
   if(!index)navigate("manutencao",35);
   else if(index==1){if(agendaStore.hasDate&&agendaStore.hasOdometer){fleetClockConfirm(&vehicleClock,vehicleClock.day,millis());agendaRuntime.odometerConfirmed=1;saveFleet();fleetHint="Valores confirmados para esta partida.";}else fleetHint="Informe a data e o odometro primeiro.";dirty=true;}
   else navigate("economia",33);
  }
  return true;
 }
 return true;
}
