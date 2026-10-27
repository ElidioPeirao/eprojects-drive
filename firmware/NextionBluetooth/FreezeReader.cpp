#include "ObdReader.h"

bool ObdReader::freezeEvent(EventType type,uint32_t request,unsigned detail,uint32_t number,const char *message,bool valid){
 Event e={};e.type=type;e.at=request;e.detail=detail;e.number=number;e.valid=valid;snprintf(e.text,sizeof(e.text),"%s",message);
 return queue&&xQueueSend(queue,&e,pdMS_TO_TICKS(300))==pdTRUE;
}
void ObdReader::freezeFrame(const Job &job){
 const bool resume=running;String reply;unsigned result=FF_ERROR,headers=0,missing=0,success=0;
 uint32_t owner=job.ecu,began=millis(),validValues=0,eventOdometer=0;bool haveOdometer=false;int32_t values[FF_FIELD_COUNT]={};uint16_t other=0;bool ready=false,restored=false;
 freezeEvent(FF_BEGIN,job.request,0,0,"Consultando registro da ECU...");
 auto control=[&](const char *cmd)->bool{if(!read(cmd,reply,2000))return false;String s=reply;s.trim();s.toUpperCase();return s.indexOf("OK")>=0&&s.indexOf('?')<0&&s.indexOf("ERROR")<0;};
 do{
  if(!connected()||diagnosticCancel||stopRequested){result=diagnosticCancel||stopRequested?FF_CANCELLED:FF_ERROR;break;}
  if(!running&&!start())break;
  running=false;diagnosing=true;info("Consultando Freeze Frame; painel retoma ao concluir.");
  if(!read("ATDPN",reply,2000))break;
  unsigned protocol=dtcProtocol(reply.c_str());if(!protocol)break;
  headers=protocol>=6&&protocol<=9?(protocol==7||protocol==9?8:3):6;
  ready=control("ATS1");
  if(headers!=6)ready=ready&&control("ATD0")&&control("ATCAF1");
  ready=ready&&control("ATH1");if(!ready)break;
  FreezeReply parsed={};
  if(!read("020200",reply,5000))break;
  freezeParse(reply.c_str(),headers,2,0,2,job.ecuKnown,job.ecu,&parsed);
  result=freezeOwner(&parsed,job.dtc,&owner,&other);if(result!=FF_OK)break;
  result=FF_ERROR;
  uint32_t maps[3]={};unsigned known=0;
  // Mode 02 has its own support maps; do not borrow Mode 01 capabilities.
  for(unsigned block=0;block<3&&!diagnosticCancel&&!stopRequested;++block){
   if(block&&(known&(1U<<(block-1)))&&!(maps[block-1]&1)){for(unsigned j=block;j<3;++j)known|=1U<<j;break;}
   char cmd[10];snprintf(cmd,sizeof(cmd),"02%02X00",block*32);
   if(!read(cmd,reply,2000)){if(!synchronized&&!resync()){ready=false;break;}continue;}
   freezeParse(reply.c_str(),headers,block*32,0,4,1,owner,&parsed);uint32_t raw=0;
   if(freezeRaw(&parsed,&raw)){maps[block]=raw;known|=1U<<block;}
  }
  if(!ready)break;
  unsigned consecutive=0;
  for(unsigned field=0;field<FF_FIELD_COUNT;++field){
   if(diagnosticCancel||stopRequested||!connected())break;
   if(millis()-began>35000){missing+=FF_FIELD_COUNT-field;break;}
   const SignalDef *def=&SIGNALS[FF_SIGNALS[field]];unsigned block=def->pid/32,bit=32-def->pid%32;
   if((known&(1U<<block))&&!(maps[block]&(1UL<<bit))){++missing;continue;}
   char cmd[10];snprintf(cmd,sizeof(cmd),"02%02X00",def->pid);uint32_t raw=0;
   bool ok=read(cmd,reply,2500);
   if(ok){freezeParse(reply.c_str(),headers,def->pid,0,def->bytes,1,owner,&parsed);ok=freezeRaw(&parsed,&raw);}
   if(ok){
    values[field]=freezeValue(field,raw);validValues|=1UL<<field;
    ++success;consecutive=0;
   }else{
    ++missing;++consecutive;
    if(!synchronized&&!resync()){ready=false;break;}
    if(consecutive>=3){missing+=FF_FIELD_COUNT-field-1;break;}
   }
  }
  if(diagnosticCancel||stopRequested||!connected()){result=diagnosticCancel||stopRequested?FF_CANCELLED:FF_ERROR;break;}
  if(!ready){result=FF_ERROR;break;}
  // Optional odometer AT THE EVENT, never borrowed from the current odometer.
  if(millis()-began<35000&&read("02A600",reply,2500)){
   freezeParse(reply.c_str(),headers,0xa6,0,4,1,owner,&parsed);haveOdometer=freezeRaw(&parsed,&eventOdometer);
  }
  if(!synchronized&&!resync()){result=FF_ERROR;break;}
  if(diagnosticCancel||stopRequested){result=FF_CANCELLED;break;}
  // Detect replacement/removal of the stored snapshot while querying it.
  if(!read("020200",reply,2500)){result=FF_ERROR;break;}
  freezeParse(reply.c_str(),headers,2,0,2,1,owner,&parsed);uint32_t finalCode=0;
  if(!freezeRaw(&parsed,&finalCode)||finalCode!=job.dtc){result=FF_CHANGED;break;}
  result=success?(missing?FF_PARTIAL:FF_OK):FF_EMPTY;
  if(haveOdometer&&!freezeEvent(FF_MILEAGE,job.request,0,eventOdometer,"",true)){result=FF_ERROR;break;}
  // Publish only after the owner was revalidated; cancelled/replaced records never reach the UI.
  for(unsigned field=0;field<FF_FIELD_COUNT;++field)if(validValues&(1UL<<field)){
   if(!freezeEvent(FF_VALUE,job.request,field,(uint32_t)values[field],"",true)){result=FF_ERROR;break;}
  }
 }while(false);
 bool stopped=stopRequested.load(),cancelled=diagnosticCancel.load();
 // Cancellation only affects the query; restore live formatting before releasing UART.
 diagnosing=false;diagnosticCancel=false;stopRequested=false;
 restored=connected()&&(synchronized||resync());
 if(restored)restored=control("ATH0")&&control("ATS0");
 stopRequested=stopped;diagnosticCancel=cancelled;
 running=resume&&restored&&!stopped;
 if(cancelled||stopped)result=FF_CANCELLED;
 if(!restored&&result!=FF_CANCELLED)result=FF_ERROR;
 info(running?"Freeze Frame concluido; leitura retomada.":"Freeze Frame encerrado; leitura pausada.");
 char message[96];
 switch(result){
  case FF_OK:snprintf(message,sizeof(message),"Dados gravados pela ECU / frame 00");break;
  case FF_PARTIAL:snprintf(message,sizeof(message),"Registro parcial: %u de %u valores",success,FF_FIELD_COUNT);break;
  case FF_OTHER_DTC:{char code[6];dtcFormat(other,code);snprintf(message,sizeof(message),"Frame 00 pertence a %s, outra falha.",code);break;}
  case FF_AMBIGUOUS:snprintf(message,sizeof(message),"Mais de uma ECU: origem ambigua.");break;
  case FF_UNSUPPORTED:snprintf(message,sizeof(message),"Servico Freeze Frame nao suportado.");break;
  case FF_CANCELLED:snprintf(message,sizeof(message),"Consulta cancelada.");break;
  case FF_CHANGED:snprintf(message,sizeof(message),"Registro mudou. Consulte novamente.");break;
  case FF_EMPTY:snprintf(message,sizeof(message),"Sem registro disponivel para esta falha.");break;
  default:snprintf(message,sizeof(message),"Consulta incompleta. Confira MONITOR.");break;
 }
 diagnosticLog.format("FREEZE","%s / %u valores / ECU %lX",message,success,(unsigned long)owner);
 freezeEvent(FF_FINISH,job.request,result,owner,message,restored);
}
