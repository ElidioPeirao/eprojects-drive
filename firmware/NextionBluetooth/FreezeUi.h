#pragma once
void freezeText(unsigned slot,unsigned x,unsigned y,unsigned w,unsigned h,const String &value,uint16_t color=65535,uint16_t bg=UI_BG){
 if(slot>=16)return;
 String key=value+":"+String(color)+":"+String(bg);
 if(freezeShown[slot]==key)return;
 indicatorText(x,y,w,h,value,color,bg);freezeShown[slot]=key;
}
void startFreeze(){
 const auto &group=dtcGroups[dtcTab];if(dtcSelected>=group.count)return;
 const auto &entry=group.entries[dtcSelected];
 // Same session cache is discarded before any new request; failed refresh cannot show stale data.
 if(freezeBusy){freezeStatus="Consulta em andamento.";dirty=true;return;}
 ++freezeRequest;if(!freezeRequest)++freezeRequest;
 bool simulation=demoActive.load();char *end=nullptr;uint32_t ecu=strtoul(entry.ecu,&end,16);
 bool known=end!=entry.ecu&&*end==0;
 freezeReset(&frozen,freezeRequest,entry.value,ecu,simulation);freezePage=0;resetFreezePaint();
 if(simulation){
  if(dtcTab==0&&entry.value==0x0300){
   static const int32_t values[FF_FIELD_COUNT]={2340,62,94,613,372,165,2440,350,14600,1410,42,-80,-120,101,104};
   for(unsigned i=0;i<FF_FIELD_COUNT;++i)frozen.values[i]=values[i];
   frozen.hasMileage=true;frozen.mileage10=1234567;
   frozen.valid=(1UL<<FF_FIELD_COUNT)-1;frozen.state=FF_OK;freezeStatus="SIMULACAO / registro ilustrativo";
  }else{frozen.state=FF_EMPTY;freezeStatus="SIMULACAO / sem registro desta falha";}
  dirty=true;return;
 }
 if(busy){frozen.state=FF_ERROR;freezeStatus="Aguarde a operacao atual terminar.";dirty=true;return;}
 if(!linkUp||demoRequested){frozen.state=FF_ERROR;freezeStatus="Conecte o adaptador OBD2.";dirty=true;return;}
 Job job={};job.type=READ_FREEZE;job.request=freezeRequest;job.ecu=ecu;job.ecuKnown=known;job.dtc=entry.value;
 autoStartAt=0;obd.prepareStart();obd.prepareDiagnostics();freezeBusy=true;busy=true;frozen.state=FF_READING;freezeStatus="Consultando registro da ECU...";
 if(xQueueSend(jobs,&job,0)!=pdTRUE){freezeBusy=false;busy=false;frozen.state=FF_ERROR;freezeStatus="Fila ocupada. Toque Consultar.";}
 dirty=true;
}
void renderFreeze(){
 if(!freezeOpen||activePage!=14)return;
 if(!freezePainted){
  command("tsw 255,0");command("vis 255,0");command("fill 0,0,480,320,"+String(UI_BG));
  indicatorText(12,5,456,30,"FREEZE FRAME / DADOS GRAVADOS",themeAccent(),UI_BG);

  freezePainted=true;
 }
 char code[6],ecu[12];dtcFormat(frozen.dtc,code);snprintf(ecu,sizeof(ecu),"%lX",(unsigned long)frozen.ecu);
 freezeText(14,12,35,456,24,String(code)+" / frame 00 / "+(frozen.simulated?String("TESTE"):String("ECU ")+ecu),38066);
 freezeText(0,12,62,456,24,freezeStatus,frozen.state==FF_READING?64512:38066);
 freezeText(15,12,278,456,24,freezePage==3?"Visto pelo DRIVE nao e a data da falha":"--- = nao gravado ou nao recebido",38066);
 for(unsigned row=0;row<FF_ROWS;++row){
  if(freezePage==3){
   static const char *labels[]={"Data da falha / ECU","Hora da falha / ECU","Visto pelo DRIVE","KM no evento / ECU","Fonte da data DRIVE"};
   String value=row==0||row==1?"Sem dado generico":row==2?freezeObservedDate():row==4?(frozen.simulated?"Simulada":"Data manual / sessao"):"Nao informado";
   if(row==3&&frozen.hasMileage){char b[30];kilometerFormat(KM_OBD_TOTAL,frozen.mileage10,b,sizeof(b));value=b;}
   freezeText(1+row*2,16,92+row*24,235,23,labels[row],38066);freezeText(2+row*2,254,92+row*24,210,23,value);continue;
  }
  unsigned field=freezePage*FF_ROWS+row,index=FF_SIGNALS[field];char formatted[24];String value="---";
  if(frozen.valid&(1UL<<field)){signalFormat(index,frozen.values[field],formatted,sizeof(formatted));value=formatted;value.replace('.',',');value+=" ";value+=SIGNALS[index].unit;}
  freezeText(1+row*2,16,92+row*24,235,23,SIGNALS[index].label,38066);
  freezeText(2+row*2,254,92+row*24,210,23,value,65535);
 }
 freezeText(11,12,220,140,44,freezeBusy?"Cancelar":freezePage?"Anterior":"Consultar",65535,UI_CARD);
 freezeText(12,164,220,140,44,"Voltar",65535,UI_CARD);
 freezeText(13,316,220,152,44,String(freezePage+1)+"/4 Proximos",UI_BG,themeAccent());
}
void freezeTap(int x,int y){
 if(activePage!=14||!uiAction(&uiSession,uiSession.token))return;
 if(!freezeOpen){
  if(x>=188&&x<468&&y>=48&&y<77){const auto&g=dtcGroups[dtcTab];if(dtcSelected<g.count)DtcLibraryUi::openEntry(g.entries[dtcSelected].value);return;}
  if(x>=12&&x<468&&y>=235&&y<268){freezeOpen=true;startFreeze();dirty=true;}
  return;
 }
 if(y<220||y>=264)return;
 if(x>=164&&x<304){if(freezeBusy)obd.cancelDiagnostics();freezeOpen=false;navigate("falha",14);return;}
 if(x>=12&&x<152){
  if(freezeBusy){obd.cancelDiagnostics();freezeStatus="Cancelando consulta...";dirty=true;}
  else if(freezePage){--freezePage;dirty=true;}
  else startFreeze();
 }else if(x>=316&&x<468){freezePage=(freezePage+1)%4;dirty=true;}
}
void finishFreezeIfIdle(){
 // A full event queue or a discarded job must not leave the modal permanently busy.
 // Allow a queued FF_FINISH to reach processEvents after the radio task releases busy.
 static uint32_t idleAt=0;
 if(!freezeBusy||busy.load()){idleAt=0;return;}
 if(!idleAt){idleAt=millis();return;}
 if(millis()-idleAt>=1000){
  freezeBusy=false;frozen.state=FF_ERROR;frozen.valid=0;frozen.hasMileage=false;
  freezeStatus="Consulta interrompida. Tente novamente.";dirty=true;idleAt=0;
 }
}
