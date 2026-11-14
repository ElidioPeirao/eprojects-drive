#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "Config.h"
#include "Product.h"
#include "UpdateAccess.h"
#include "UploadProbe.h"
#include "UsbBaud.h"
#include "UploadGate.h"
#include "UploadAck.h"
namespace NxMaintenance {
inline bool (*beforeUpload)()=nullptr;
inline void console(Preferences &prefs,HardwareSerial &h,bool (*client)(const String&)=nullptr);
inline void send(HardwareSerial &h,const char *s) {
 h.print(s);h.write(0xff);h.write(0xff);h.write(0xff);h.flush();
}
inline bool detect(HardwareSerial &h,uint32_t rate,bool verbose=false) {
 h.flush(true);h.end();h.begin(rate,SERIAL_8N1,NEXTION_RX_PIN,NEXTION_TX_PIN);delay(100);while(h.available())h.read();
 h.write(0xff);h.write(0xff);h.write(0xff);h.flush();delay(150);send(h,"connect");
 String response;uint32_t count=0;uint32_t start=millis();
 while(millis()-start<750) {
  while(h.available()){char c=h.read();++count;if(response.length()<256)response+=c;}
  if(response.indexOf("comok")>=0 && response.endsWith(String("\xff\xff\xff"))){
   if(verbose){Serial.printf("BAUD %lu: NEXTION IDENTIFICADO\n",(unsigned long)rate);Serial.println(response);}
   return true;
  }delay(1);
 }
 if(verbose){
  Serial.printf("BAUD %lu: %lu bytes, sem comok. HEX: ",(unsigned long)rate,(unsigned long)count);
  for(size_t i=0;i<response.length();++i)Serial.printf("%02X ",(uint8_t)response[i]);
  Serial.println();
 }
 return false;
}
inline void prepare(HardwareSerial &h,bool bridge) {
 delay(900);
 const uint32_t rates[]={9600,115200,57600,38400,19200,4800,2400};
 bool found=false;
 for(uint32_t rate:rates)if(detect(h,rate)){found=true;break;}
 if(found){send(h,"sleep=0");char cmd[32];snprintf(cmd,sizeof(cmd),"baud=%u",bridge?115200U:NEXTION_BAUD);send(h,cmd);delay(80);}
 h.updateBaudRate(bridge?115200:NEXTION_BAUD);
 while(h.available())h.read();
}
inline bool speed(HardwareSerial &h,uint32_t target) {
 prepare(h,false);
 if(!detect(h,NEXTION_BAUD))return false;
 if(target==NEXTION_BAUD)return true;
 char cmd[32];snprintf(cmd,sizeof(cmd),"baud=%lu",(unsigned long)target);
 send(h,cmd);delay(250);
 return detect(h,target);
}
// Consulta a versao da IHM depois do boot. Nao roda durante o fluxo binario.
inline bool design12(HardwareSerial &h){
 while(h.available())h.read();
 send(h,"get ui");
 uint32_t began=millis();uint8_t packet[8]={};unsigned used=0;
 while(millis()-began<450){
  while(h.available()){
   uint8_t c=h.read();
   if(!used){if(c!=0x71)continue;packet[used++]=c;continue;}
   packet[used++]=c;
   if(used==8){
    if(packet[5]==255&&packet[6]==255&&packet[7]==255){
     uint32_t version=(uint32_t)packet[1]|((uint32_t)packet[2]<<8)|((uint32_t)packet[3]<<16)|((uint32_t)packet[4]<<24);
     return version>=12;
    }
    used=0;
   }
  }delay(1);
 }
 return false;
}
inline void completed(HardwareSerial &h,Preferences &prefs) {
 prefs.putBool("nxbridge",false);prefs.putBool("nxconfirm",true);
 delay(1800);prepare(h,false);bool modern=design12(h);if(modern)send(h,"theme=0");uint32_t confirmationToken=(millis()%2147483646U)+1;char nav[40];snprintf(nav,sizeof(nav),"navid=%lu",(unsigned long)confirmationToken);send(h,nav);prefs.putBool("hmidesign",modern);send(h,"bkcmd=0");send(h,modern?"page concluido":"page atualizar");
 send(h,"tUpdate.txt=\"Envio concluido. Confirme para reiniciar.\"");
 send(h,"tDetail.txt=\"O sistema tentara reconectar ao ultimo adaptador.\"");
 send(h,"tAction.txt=\"Confirmar e reiniciar\"");send(h,"vis hBack,0");send(h,"tsw hStart,1");
 if(modern){send(h,"tConn.txt=\"Aguardando reinicio\"");send(h,"tUpdate.txt=\"Atualizacao concluida\"");send(h,"tDetail.txt=\"Confirme para reiniciar\"");}
 String line;
 for(;;){
  while(h.available()){char c=h.read();if(c=='\n'){String action=line;
   if(line.startsWith("@DO:")){int sep=line.indexOf(':',4);String number=line.substring(4,sep);if(sep>4&&number==String(confirmationToken))action="@"+line.substring(sep+1);else action="";}
   if(action=="@UPDATE:CONFIRM"||action=="@UPDATE:START"){prefs.putBool("nxconfirm",false);prefs.putBool("nxpermit",false);prefs.putBool("resume_bt",true);ESP.restart();}line="";}else if(c>=32&&c<127&&line.length()<80)line+=c;}
  console(prefs,h);send(h,"hb=0");delay(100);
 }
}
inline void request(Preferences &prefs,HardwareSerial &h,uint32_t target=115200,bool recovery=false,bool authorized=false) {
 if(!authorized){Serial.println("Atualizacao bloqueada. Informe a senha.");return;}
 if(beforeUpload&&!beforeUpload())return;
 prefs.putBool("resume_bt",true);
 // Taxa USB e taxa inicial do display sao independentes.
 if(prefs.putBool("nxconfirm",false)!=1 || prefs.putUInt("nxrate",target)!=4 || prefs.putBool("nxpermit",true)!=1 || prefs.putBool("nxbridge",true)!=1){
  Serial.println("Erro salvando modo ponte.");return;
 }
 Serial.printf("ENVIO AUTORIZADO " PRODUCT_VERSION ": Editor COM USB / %lu.\n",(unsigned long)target);
 Serial.println("Feche Monitor Serial. Aguarde a tela Pronto. Apos envio confirme na IHM.");
 Serial.flush();delay(150);ESP.restart();
}
inline void uploadTrace(Preferences &prefs){
 uint8_t header[64]={0};size_t n=prefs.getBytesLength("nxhead");
 Serial.printf("\nPONTE TRACE: bytes=%u, preACK=%u, FFextra=%u, cabecalho=%s\n",
 prefs.getUInt("nxfsize",0),prefs.getUInt("nxearly",0),prefs.getUInt("nxff",0),prefs.getBool("nxhdrOK",false)?"OK":"NAO CONFIRMADO");
 Serial.printf("Comando: %s\n",prefs.getString("nxcmd","sem registro").c_str());
 Serial.printf("Recebidos=%u confirmados=%u ACKs=%u modo=%s\n",prefs.getUInt("nxsent",0),prefs.getUInt("nxcommit",0),prefs.getUInt("nxacks",0),prefs.getBool("nxfast",false)?"FAST":"CLASSICO");
 uint8_t raw[384]={0};size_t rawSize=prefs.getBytesLength("nxraw");
 if(rawSize&&rawSize<=sizeof(raw)){prefs.getBytes("nxraw",raw,rawSize);Serial.print("USB: ");for(unsigned i=0;i<rawSize;++i)Serial.printf("%02X",raw[i]);Serial.println();}
 if(n==64){prefs.getBytes("nxhead",header,64);Serial.print("HEAD: ");for(auto c:header)Serial.printf("%02X",c);Serial.println();}
}
[[noreturn]] inline void bridge(HardwareSerial &h,Preferences &prefs) {
 // Nao usa BOOT como saida: DTR do USB tambem aciona GPIO0.
 const uint32_t rates[]={9600,115200,38400,19200,57600,4800,2400};
 bool found=false;uint32_t bridgeToken=(millis()%2147483646U)+1;
 for(uint32_t rate:rates)if(detect(h,rate)){found=true;break;}
 if(!found)h.updateBaudRate(prefs.getUInt("nxrate",9600));
 if(found){
  bool modern=design12(h);
  char nav[40];snprintf(nav,sizeof(nav),"navid=%lu",(unsigned long)bridgeToken);send(h,nav);
  send(h,"bkcmd=0");send(h,"sleep=0");send(h,"page atualizar");
  send(h,"tUpdate.txt=\"Pronto para receber a atualizacao\"");
  send(h,"tDetail.txt=\"Mantenha o display ligado.\"");
  send(h,"tAction.txt=\"Aguardando arquivo\"");
  send(h,"vis hBack,1");send(h,"tsw hStart,0");
  if(modern){send(h,"tConn.txt=\"Manutencao\"");send(h,"tConn.pco=64512");}
 }
 // O PC pode sondar em 9600 e depois mudar. RX continua instalado.
 Serial.flush();Serial.updateBaudRate(115200);while(Serial.available())Serial.read();
 NxUsbBaud::arm();
 NxUploadProbe probe;NxUploadGate gate;NxUploadAck ack;
 uint8_t rawTrace[384]={0};size_t rawUsed=0;uint32_t rawAt=0;bool rawDirty=false;bool auditSaved=false,uploadFailed=false,transferring=false;uint32_t sent=0,acks=0,lastUploadRx=0;
 auto saveAudit=[&](){
  if(auditSaved)return;
  prefs.putUInt("nxfsize",probe.fileSize);prefs.putString("nxcmd",probe.command);
  prefs.putBytes("nxhead",gate.header,gate.used);prefs.putBool("nxhdrOK",gate.valid(probe.fileSize));
  prefs.putUInt("nxearly",gate.early);prefs.putUInt("nxff",gate.skipped);
  prefs.putUInt("nxsent",sent);prefs.putUInt("nxcommit",ack.committed);prefs.putUInt("nxacks",ack.acks);prefs.putBool("nxfast",probe.fast);
  if(rawUsed)prefs.putBytes("nxraw",rawTrace,rawUsed);auditSaved=true;
 };
 uint32_t edgeCount=0,edgeTime=millis(),heartbeat=millis();
 bool measured=false;uint8_t data[512];String touch,usbLine;bool touchLine=false;
 auto cancel=[&](){prefs.putBool("nxbridge",false);prefs.putBool("nxconfirm",false);prefs.putBool("nxpermit",false);ESP.restart();};
 uint32_t armedAt=millis();
 for(;;){
  if(!transferring&&millis()-armedAt>120000)cancel(); // Fecha espera autorizada abandonada.
  if(!transferring){
   uint32_t nowEdges=NxUsbBaud::edges();
   if(nowEdges!=edgeCount){edgeCount=nowEdges;edgeTime=millis();}
   uint32_t rate=NxUsbBaud::read();
   if(rate&&!measured&&millis()-edgeTime>=3){
    measured=true;
    if(rate!=Serial.baudRate()){
     Serial.flush();Serial.updateBaudRate(rate);
     while(Serial.available())Serial.read(); // bytes amostrados na taxa anterior
     probe=NxUploadProbe();usbLine="";
     h.write(0xff);h.write(0xff);h.write(0xff);send(h,"connect");
    }
   }
   if(edgeCount&&millis()-edgeTime>30){NxUsbBaud::arm();edgeCount=0;measured=false;}
  }
  size_t n=h.available();
  if(n){
   n=h.read(data,n>sizeof(data)?sizeof(data):n);
   if(transferring){
    Serial.write(data,n);
    for(size_t k=0;k<n;++k)ack.feed(data[k],sent);
    gate.ready=ack.ready;acks=ack.acks;
    if(probe.fileSize&&ack.complete(sent)){
     Serial.flush();NxUsbBaud::stop();saveAudit();completed(h,prefs);
    }
   }else{
    for(size_t k=0;k<n;++k){
     char c=data[k];
     if(c=='@'){touchLine=true;touch="";}
     if(touchLine){
      if(c=='\n'){if(touch=="@UPDATE:CANCEL"||touch=="@DO:"+String(bridgeToken)+":UPDATE:CANCEL")cancel();touchLine=false;touch="";}
      else if(touch.length()<80)touch+=c;else{touchLine=false;touch="";}
     }else Serial.write(data[k]);
    }
   }
  }
  n=Serial.available();
  if(n){
   n=Serial.read(data,n>sizeof(data)?sizeof(data):n);
   if(uploadFailed){
    for(size_t k=0;k<n;++k){char c=data[k];if(c=='\n'||c=='\r'){if(usbLine=="PONTESTATUS")uploadTrace(prefs);else if(usbLine=="SAIR")cancel();usbLine="";}else if(c>=32&&c<127&&usbLine.length()<40)usbLine+=c;}
   }else if(transferring){
    lastUploadRx=millis();
    if(sent+n>probe.fileSize){while(true)delay(100);} // arquivo excedente: nunca sinaliza sucesso
    n=gate.filter(data,n);
    if(n){h.write(data,n);sent+=n;}
   }else{
    size_t kept=n>sizeof(rawTrace)?sizeof(rawTrace):n;
    if(rawUsed+kept>sizeof(rawTrace)){size_t drop=rawUsed+kept-sizeof(rawTrace);memmove(rawTrace,rawTrace+drop,rawUsed-drop);rawUsed-=drop;}
    memcpy(rawTrace+rawUsed,data+n-kept,kept);rawUsed+=kept;rawAt=millis();rawDirty=true;
    size_t start=0;
    for(size_t i=0;i<n;++i){
     char c=data[i];
     if(c=='\n'||c=='\r'){if(usbLine=="SAIR")cancel();else if(usbLine=="PONTESTATUS")uploadTrace(prefs);usbLine="";}
     else if(c>=32&&c<127&&usbLine.length()<40)usbLine+=c;else usbLine="";
     uint32_t nextRate=probe.feed(data[i]);
     if(nextRate){
      ack.size=probe.fileSize;
      h.write(data+start,i+1-start);h.flush(true);
      NxUsbBaud::stop();
      // Reinicia as UARTs como no caminho validado em transferencias completas.
      h.end();h.begin(nextRate,SERIAL_8N1,NEXTION_RX_PIN,NEXTION_TX_PIN);
      Serial.flush(true);Serial.end();Serial.begin(nextRate,SERIAL_8N1,3,1);
      transferring=true;lastUploadRx=millis();start=i+1;break;
     }
    }
    if(n>start){
     if(transferring){size_t count=gate.filter(data+start,n-start);if(count){h.write(data+start,count);sent+=count;}}
     else h.write(data+start,n-start);
    }
   }
  }
  if(transferring&&!uploadFailed&&millis()-lastUploadRx>6000){saveAudit();uploadFailed=true;usbLine="";}
  if(!transferring&&rawDirty&&millis()-rawAt>1200){prefs.putBytes("nxraw",rawTrace,rawUsed);rawDirty=false;}
  if(!transferring&&probe.used==0&&millis()-heartbeat>1500){send(h,"hb=0");heartbeat=millis();}
  delay(1);
 }
}
inline void diagnose(HardwareSerial &h) {
 Serial.println("\n=== TESTE DE VELOCIDADES " PRODUCT_VERSION " ===");
 const uint32_t rates[]={9600,19200,38400,57600,115200};
 for(uint32_t rate:rates){
  bool ok=speed(h,rate);
  Serial.printf("TESTE %lu: %s\n",(unsigned long)rate,ok?"OK":"FALHOU");
 }
 prepare(h,false);
 Serial.println("=== FIM DIAG ===");
}
inline void probe(HardwareSerial &h) {
 Serial.println("\n=== TESTE DE COMUNICACAO " PRODUCT_VERSION " ===");
 const uint32_t rates[]={9600,19200,38400,57600,115200};
 uint32_t found=0;
 for(uint32_t rate:rates){
  bool ok=detect(h,rate,true);
  Serial.printf("UART configurada=%lu, identificacao=%s\n",(unsigned long)h.baudRate(),ok?"OK":"FALHOU");
  if(ok)found=rate;
 }
 if(found){
  detect(h,found);
  char cmd[32];snprintf(cmd,sizeof(cmd),"baud=%u",NEXTION_BAUD);send(h,cmd);delay(200);
 }
 h.flush(true);h.end();h.begin(NEXTION_BAUD,SERIAL_8N1,NEXTION_RX_PIN,NEXTION_TX_PIN);
 Serial.println("=== FIM PROBE ===");
}
inline void console(Preferences &prefs,HardwareSerial &h,bool (*client)(const String&)) {
 static String line;
 static UpdateAccess usbAccess={};
 for(unsigned consoleBytes=0;consoleBytes<256&&Serial.available();++consoleBytes){
  char c=Serial.read();
  if(c=='\r'||c=='\n'){
   line.trim();line.toUpperCase();
   if(client&&client(line)){line="";continue;}
   if(line.startsWith("CONFIRMAR:")){
    String secret=line.substring(10);updateOpen(&usbAccess,millis());
    if(secret.length()>=4&&secret.length()<=8)for(unsigned i=0;i<secret.length();++i)updateDigit(&usbAccess,secret[i],millis());
    if(updateSubmit(&usbAccess,millis())&&updateConsume(&usbAccess,millis())){
     if(prefs.getBool("nxconfirm",false)){prefs.putBool("nxbridge",false);prefs.putBool("nxconfirm",false);prefs.putBool("nxpermit",false);prefs.putBool("resume_bt",true);Serial.println("REINICIO AUTORIZADO");Serial.flush();ESP.restart();}
     else Serial.println("Nenhuma atualizacao aguardando confirmacao.");
    }else Serial.println("Confirmacao bloqueada: senha invalida.");secret="";
   }
   else if(line=="PONTE"||line.startsWith("PONTE:")||line.startsWith("RECUPERAR:")){
    bool recovery=line.startsWith("RECUPERAR:");
    String value=line.substring(recovery?10:6);int sep=value.indexOf(':');
    String rateText=sep>=0?value.substring(0,sep):String("");
    String secret=sep>=0?value.substring(sep+1):String("");
    uint32_t target=rateText.toInt();
    bool rateOk=rateText==String(target)&&(target==9600||target==19200||target==38400||target==57600||target==115200);
    updateOpen(&usbAccess,millis());
    if(rateOk&&secret.length()<=8)for(unsigned i=0;i<secret.length();++i)updateDigit(&usbAccess,secret[i],millis());
    if(rateOk&&updateSubmit(&usbAccess,millis())&&updateConsume(&usbAccess,millis()))request(prefs,h,target,recovery,true);
    else Serial.println("Bloqueado. Use PONTE:115200:SENHA (com nova linha).");
    secret="";value="";
   }
   else if(line=="PONTESTATUS")uploadTrace(prefs);
   else if(line=="DIAG")diagnose(h);
   else if(line=="PROBE")probe(h);
   else if(line.length())Serial.println("Comandos: DIAG, PROBE, PONTE:115200:SENHA (com nova linha).");
   line="";
  }else if(c>=32&&c<127){if(line.length()<40)line+=c;else line="";}
 }
}
}
