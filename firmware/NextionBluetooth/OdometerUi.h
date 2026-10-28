#pragma once
void resetKilometerPaint(){kilometerPainted=false;for(auto &v:kilometerShown)v="\x01";}
void invalidateKilometers(){
 if(kilometerBusy)obd.cancelDiagnostics();
 ++kilometerRequest;if(!kilometerRequest)++kilometerRequest;
 kilometerBusy=kilometerOpen=false;kilometerCount=kilometerPage=0;kilometerState=KM_UNREAD;kilometerSimulated=false;resetKilometerPaint();
}
void kilometerText(unsigned slot,unsigned x,unsigned y,unsigned w,unsigned h,const String &value,uint16_t color=65535,uint16_t bg=UI_BG){
 if(slot>=14)return;String key=value+":"+String(color);
 if(kilometerShown[slot]!=key){indicatorText(x,y,w,h,value,color,bg);kilometerShown[slot]=key;}
}
void startKilometers(){
 if(kilometerBusy)return;
 ++kilometerRequest;if(!kilometerRequest)++kilometerRequest;
 kilometerCount=kilometerPage=0;kilometerPartial=false;kilometerSimulated=demoActive.load();resetKilometerPaint();
 if(kilometerSimulated){
  kilometerRows[0]={0x7e8,1234567,KM_OBD_TOTAL};kilometerRows[1]={0x7e9,1234560,KM_OBD_TOTAL};
  kilometerRows[2]={0x7e8,240,KM_SINCE_CLEAR};kilometerRows[3]={0x7e8,0,KM_WITH_MIL};
  kilometerCount=4;kilometerState=KM_OK;kilometerStatus="MODO TESTE / valores ilustrativos";dirty=true;return;
 }
 if(!linkUp||demoRequested||busy){kilometerState=KM_ERROR;kilometerStatus="Conecte o OBD e aguarde a leitura.";dirty=true;return;}
 Job job={};job.type=READ_KILOMETERS;job.request=kilometerRequest;obd.prepareStart();obd.prepareDiagnostics();autoStartAt=0;
 kilometerBusy=true;busy=true;kilometerState=KM_READING;kilometerStatus="Consultando quilometragem...";
 if(xQueueSend(jobs,&job,0)!=pdTRUE){kilometerBusy=false;busy=false;kilometerState=KM_ERROR;kilometerStatus="Fila ocupada. Tente novamente.";}
 dirty=true;
}
void renderKilometers(){
 if(!kilometerOpen||activePage!=13)return;
 if(!kilometerPainted){
  command("tsw 255,0");command("vis 255,0");command("fill 0,0,480,320,"+String(UI_BG));
  indicatorText(12,5,456,30,"QUILOMETRAGEM / CONSULTA",themeAccent(),UI_BG);
  indicatorText(12,278,456,24,"Outros modulos OEM nao consultados.",38066,UI_BG);kilometerPainted=true;
 }
 kilometerText(0,12,35,456,24,kilometerPartial?"DISTANCIAS PARCIAIS / NAO E ODOMETRO":"ODOMETROS TOTAIS / POR ORIGEM",38066);
 kilometerText(1,12,62,456,24,kilometerStatus,38066);
 unsigned selected[KM_MAX_ROWS],count=0;
 for(unsigned i=0;i<kilometerCount;++i)if((!kilometerTotal(kilometerRows[i].kind))==kilometerPartial)selected[count++]=i;
 unsigned pages=max(1U,(count+KM_PAGE_ROWS-1)/KM_PAGE_ROWS);if(kilometerPage>=pages)kilometerPage=0;
 for(unsigned row=0;row<KM_PAGE_ROWS;++row){
  unsigned at=kilometerPage*KM_PAGE_ROWS+row;String source="",value="";
  if(at<count){const auto &v=kilometerRows[selected[at]];char ecu[12],formatted[30];snprintf(ecu,sizeof(ecu),"%lX",(unsigned long)v.ecu);kilometerFormat(v.kind,v.raw,formatted,sizeof(formatted));
   static const char *labels[]={"A6","F4A6","apos limpar","com MIL"};source=String("ECU ")+ecu+" / "+labels[v.kind];value=formatted;
  }else if(row==0){source=kilometerPartial?"Sem distancia parcial recebida":"Sem odometro total recebido";value="---";}
  kilometerText(2+row*2,12,92+row*29,270,25,source,38066);
  kilometerText(3+row*2,286,92+row*29,182,25,value);
 }
 kilometerText(10,12,220,105,44,kilometerBusy?"Cancelar":"Consultar",65535,UI_CARD);
 kilometerText(11,129,220,105,44,"Voltar",65535,UI_CARD);
 kilometerText(12,246,220,105,44,kilometerPartial?"Totais":"Parciais",65535,UI_CARD);
 kilometerText(13,363,220,105,44,String(kilometerPage+1)+"/"+String(pages)+" >",UI_BG,themeAccent());
}
void kilometerTap(int x,int y){
 if(!kilometerOpen||activePage!=13||!uiAction(&uiSession,uiSession.token)||y<220||y>=264)return;
 if(x>=12&&x<117){if(kilometerBusy){obd.cancelDiagnostics();kilometerStatus="Cancelando...";dirty=true;}else startKilometers();}
 else if(x>=129&&x<234){if(kilometerBusy)obd.cancelDiagnostics();kilometerOpen=false;navigate("diagnostico",13);}
 else if(x>=246&&x<351){kilometerPartial=!kilometerPartial;kilometerPage=0;dirty=true;}
 else if(x>=363&&x<468){++kilometerPage;dirty=true;}
}
void finishKilometersIfIdle(){
 static uint32_t idleAt=0;if(!kilometerBusy||busy.load()){idleAt=0;return;}if(!idleAt){idleAt=millis();return;}
 if(millis()-idleAt>=1000){kilometerBusy=false;kilometerState=KM_ERROR;kilometerCount=0;kilometerStatus="Consulta interrompida. Tente novamente.";dirty=true;idleAt=0;}
}
