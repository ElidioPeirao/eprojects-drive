#include "ObdReader.h"
void ObdReader::odometer(const Job &job){
 const bool resume=running;String reply;unsigned state=KM_ERROR,total=0,failures=0;bool ready=false;
 freezeEvent(KM_BEGIN,job.request,0,0,"Consultando quilometragem...");
 auto control=[&](const char *cmd)->bool{if(!read(cmd,reply,2000))return false;String s=reply;s.trim();s.toUpperCase();return s.indexOf("OK")>=0&&s.indexOf('?')<0&&s.indexOf("ERROR")<0;};
 do{
  if(!connected()||diagnosticCancel||stopRequested)break;
  if(!running&&!start())break;
  running=false;diagnosing=true;info("Consultando quilometragem; painel retoma ao concluir.");
  if(!read("ATDPN",reply,2000))break;
  unsigned protocol=dtcProtocol(reply.c_str());if(!protocol)break;
  unsigned headers=protocol>=6&&protocol<=9?(protocol==7||protocol==9?8:3):6;
  ready=control("ATS1");if(headers!=6)ready=ready&&control("ATD0")&&control("ATCAF1");ready=ready&&control("ATH1");if(!ready)break;
  static const char *commands[]={"01A6","22F4A6","0131","0121"};
  static const uint8_t prefixes[][3]={{0x41,0xa6,0},{0x62,0xf4,0xa6},{0x41,0x31,0},{0x41,0x21,0}};
  for(unsigned kind=0;kind<4;++kind){
   if(diagnosticCancel||stopRequested||!connected())break;
   if(kind==KM_UDS_TOTAL&&headers==6)continue;
   if(!read(commands[kind],reply,3000)){++failures;if(!synchronized&&!resync()){ready=false;break;}continue;}
   KilometerReply parsed;kilometerParse(reply.c_str(),headers,prefixes[kind],kind==KM_UDS_TOTAL?3:2,kilometerTotal(kind)?4:2,&parsed);
   if(parsed.malformed){++failures;continue;}
   for(unsigned i=0;i<parsed.count;++i){char ecu[12];snprintf(ecu,sizeof(ecu),"%lX",(unsigned long)parsed.rows[i].ecu);
    if(!freezeEvent(KM_VALUE,job.request,kind,parsed.rows[i].raw,ecu,true)){++failures;break;}++total;
   }
  }
  state=total?(failures||!ready?KM_PARTIAL:KM_OK):failures?KM_ERROR:KM_EMPTY;
 }while(false);
 bool stopped=stopRequested.load(),cancelled=diagnosticCancel.load();diagnosing=false;diagnosticCancel=false;stopRequested=false;
 bool restored=connected()&&(synchronized||resync());if(restored)restored=control("ATH0")&&control("ATS0");
 stopRequested=stopped;diagnosticCancel=cancelled;running=resume&&restored&&!stopped;
 if(cancelled||stopped)state=KM_CANCELLED;else if(!restored)state=total?KM_PARTIAL:KM_ERROR;
 const char *message=state==KM_OK?"Leituras concluidas; confira as fontes.":state==KM_PARTIAL?"Consulta parcial. Confira MONITOR.":state==KM_EMPTY?"Sem dados por estes servicos.":state==KM_CANCELLED?"Consulta cancelada.":"Falha na consulta. Confira MONITOR.";
 info(running?"Quilometragem concluida; leitura retomada.":"Quilometragem encerrada; leitura pausada.");
 freezeEvent(KM_FINISH,job.request,state,total,message,restored);
}
