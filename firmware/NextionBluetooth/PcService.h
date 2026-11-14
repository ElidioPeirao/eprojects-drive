#pragma once
// Executed only from the main loop. No Bluetooth calls, OBD requests, NVS writes,
// display commands or waits belong to this service.
namespace PcService {
using PcLink::Packet;
PcLink::SampleQueue samples;PcLink::Budget budget;
uint32_t heartbeat=0,seq=0,logCursor=0,logLost=0,statusAt=0,raceAt=0,scanAt=0,dataAt=0;
uint32_t seenAt[SIGNAL_COUNT]={};int32_t seenValue[SIGNAL_COUNT]={};bool seenValid[SIGNAL_COUNT]={};
unsigned meta=0,schedulerSlot=0,interval=50;bool hello=false,initial=false;
uint32_t diagHash=0,transferHash=0,diagRevision=0;int diagGroup=-2;unsigned diagRow=0;
void head(Packet&p,const char*kind){p.fmt("\n@DRIVE {\"type\":\"%s\",\"s\":%lu,\"t\":%lu",kind,(unsigned long)(seq+1),(unsigned long)millis());}
bool send(Packet&p){p.put("}\n");if(!p.good)return false;budget.refill(millis());if(Serial.availableForWrite()<(int)p.used||p.used>budget.tokens)return false;if(!budget.take(p.used))return false;size_t wrote=Serial.write((const uint8_t*)p.data,p.used);if(wrote!=p.used)return false;++seq;return true;}
void capture(unsigned id,int32_t value,bool valid,uint32_t at){if(id>=SIGNAL_COUNT||!PcLink::active.load())return;samples.push({at,value,(uint8_t)id,(uint8_t)valid,(uint8_t)demoActive.load()});seenAt[id]=readings[id].at;seenValue[id]=value;seenValid[id]=valid;}
bool catalog(){if(meta>=SIGNAL_COUNT)return false;Packet p;head(p,"meta");p.fmt(",\"id\":%u,\"name\":",meta);p.json(SIGNALS[meta].label);p.put(",\"unit\":");p.json(SIGNALS[meta].unit);p.fmt(",\"d\":%u",SIGNALS[meta].decimals);if(!send(p))return false;++meta;return true;}
bool state(){if(millis()-statusAt<1000)return false;Packet p;head(p,"status");p.fmt(",\"link\":%u,\"reading\":%u,\"sim\":%u,\"page\":%d,\"selected\":%lu,\"known\":%lu,\"available\":%lu,\"rtt\":%lu,\"queries\":%lu,\"errors\":%lu,\"protocol\":%u,\"sampleLost\":%lu,\"logLost\":%lu,\"shift\":%u,\"peer\":",linkUp?1:0,obdReading?1:0,demoActive.load()?1:0,activePage,(unsigned long)selectedSignals,(unsigned long)pidKnown,(unsigned long)pidAvailable,(unsigned long)obd.responseMs(),(unsigned long)obd.queryCount(),(unsigned long)obd.failures(),obd.protocol(),(unsigned long)samples.dropped,(unsigned long)logLost,currentExperience().shiftRpm);p.json(peerName.c_str());p.put(",\"profile\":");p.json(profileTitle().c_str());p.put(",\"message\":");p.json(obdStatus.c_str());if(!send(p))return false;statusAt=millis();return true;}
bool values(){if(!samples.count||millis()-dataAt<interval)return false;Packet p;head(p,"data");unsigned take=samples.count>8?8:samples.count;bool sim=samples.peek(0).simulated;p.fmt(",\"sim\":%u,\"lost\":%lu,\"v\":[",sim?1:0,(unsigned long)samples.dropped);unsigned n=0;for(;n<take;++n){const auto&s=samples.peek(n);if(s.simulated!=sim)break;if(n)p.put(",");p.fmt("[%u,",s.id);if(s.valid)p.fmt("%ld",(long)s.value);else p.put("null");p.fmt(",%lu]",(unsigned long)s.at);}p.put("]");if(!send(p))return false;samples.pop(n);dataAt=millis();return true;}
bool logs(){uint32_t cursor=logCursor,lostTotal=0;char rows[4][DiagnosticLog::WIDTH];unsigned count=0;for(;count<4;++count){uint32_t n=0,lost=0;if(!diagnosticLog.nextAfter(cursor,rows[count],n,lost))break;cursor=n;lostTotal+=lost;}if(!count)return false;Packet p;head(p,"logs");p.fmt(",\"end\":%lu,\"lost\":%lu,\"rows\":[",(unsigned long)cursor,(unsigned long)lostTotal);for(unsigned i=0;i<count;++i){if(i)p.put(",");p.json(rows[i]);}p.put("]");if(!send(p))return false;logCursor=cursor;logLost+=lostTotal;return true;}
bool race(){if(millis()-raceAt<(racing.enabled?200U:1000U))return false;Packet p;head(p,"race");p.fmt(",\"sim\":%u,\"ready\":%u,\"running\":%u,\"enabled\":%u,\"valid\":%u,\"launch\":%lu,\"records\":[",demoActive.load()?1:0,racing.ready,racing.running,racing.enabled,racing.valid,(unsigned long)racing.launchAt);for(unsigned i=0;i<RACE_COUNT;++i){const auto&v=racing.records[i];if(i)p.put(",");p.fmt("[%lu,%lu,%lu,%lu,%lu]",(unsigned long)v.lastMs,(unsigned long)v.bestMs,(unsigned long)v.lastTrap10,(unsigned long)v.bestTrap10,(unsigned long)v.runs);}p.put("]");if(!send(p))return false;raceAt=millis();return true;}
uint32_t dtcHash(){uint32_t h=dtcMilKnown?17U+(dtcMilOn?1:0):3U;h=h*33+DtcLibrary::contextRevision();for(unsigned g=0;g<3;++g){h=h*33+dtcGroups[g].count+dtcGroups[g].state;for(unsigned i=0;i<dtcGroups[g].count;++i){h=h*33+dtcGroups[g].entries[i].value;for(const char*c=dtcGroups[g].entries[i].ecu;*c;++c)h=h*33+(unsigned char)*c;}}return h;}
bool diagnostics(){if(dtcBusy){diagGroup=-2;return false;}uint32_t h=dtcHash();if(diagGroup==-2&&h==diagHash)return false;if(diagGroup==-2){Packet p;head(p,"dtc_begin");p.fmt(",\"rev\":%lu,\"sim\":%u,\"mil\":%d,\"states\":[%u,%u,%u],\"message\":",(unsigned long)(diagRevision+1),demoActive.load()?1:0,dtcMilKnown?(dtcMilOn?1:0):-1,dtcGroups[0].state,dtcGroups[1].state,dtcGroups[2].state);p.json(dtcStatus.c_str());if(!send(p))return false;++diagRevision;transferHash=h;diagGroup=0;diagRow=0;return true;}
 while(diagGroup<3&&diagRow>=dtcGroups[diagGroup].count){++diagGroup;diagRow=0;}Packet p;if(diagGroup>=3){head(p,"dtc_end");p.fmt(",\"rev\":%lu",(unsigned long)diagRevision);if(!send(p))return false;diagHash=transferHash;diagGroup=-2;return true;}
 head(p,"dtc_rows");p.fmt(",\"rev\":%lu,\"group\":%d,\"rows\":[",(unsigned long)diagRevision,diagGroup);unsigned take=0;for(;take<3&&diagRow+take<dtcGroups[diagGroup].count;++take){auto&v=dtcGroups[diagGroup].entries[diagRow+take];if(take)p.put(",");p.fmt("[%u,",v.value);p.json(v.ecu);p.put(",");DtcDb::Result lookup;if(!DtcLibrary::lookup(v.value,false,lookup))return false;char description[97];snprintf(description,sizeof(description),"%s",(lookup.status==DtcDb::Found?(lookup.scope?"["+String(DtcLibrary::scopeName(lookup.scope))+"] ":String(""))+lookup.text:dtcBuiltinDescription(v.value)).c_str());p.json(description);p.put("]");}p.put("]");if(!send(p))return false;diagRow+=take;return true;}
}
void pcSample(unsigned id,int32_t value,bool valid,uint32_t at){PcService::capture(id,value,valid,at);}
bool pcCommand(const String &line){
 if(recorderCommand(line))return true;
 if(!line.startsWith("PC:"))return false;
 if(line=="PC:DTC:READ"||line=="PC:DTC:CANCEL"||line=="PC:DTC:CLEAR:CONFIRM"){
  if(!PcLink::active.load())return true;
  if(line=="PC:DTC:CANCEL"){obd.cancelDiagnostics();return true;}
  if(line=="PC:DTC:READ"){handle("DTC:READ");return true;}
  if(dtcBusy||busy){diagnosticLog.write("PC","Aguarde a operacao atual antes de limpar.");return true;}
  if(demoActive){for(unsigned i=0;i<2;++i){dtcGroups[i].count=0;dtcGroups[i].state=DTC_OK;}dtcMilOn=false;dtcMilKnown=true;dtcStatus="SIMULACAO: falhas apagadas apenas no teste.";return true;}
  if(!linkUp){diagnosticLog.write("PC","Limpeza recusada: OBD desconectado.");return true;}
  autoStartAt=0;obd.prepareStart();obd.prepareDiagnostics();dtcBusy=true;dtcStatus="Verificando condicoes para apagar...";enqueue(CLEAR_DTC);return true;
 }
 if(line=="PC:HELLO"){++Recorder::pcEpoch;Recorder::catalogCursor=-1;if(Recorder::replies)xQueueReset(Recorder::replies);PcLink::active=true;PcService::heartbeat=millis();PcService::samples.clear();PcService::hello=true;PcService::meta=0;PcService::seq=0;PcService::logCursor=PcService::logLost=0;PcService::statusAt=millis()-1000;PcService::raceAt=millis()-1000;PcService::diagHash=0;PcService::diagGroup=-2;PcService::initial=true;PcService::budget.at=millis();PcService::budget.tokens=1200;}
 else if(line=="PC:BYE"){PcLink::active=false;PcService::samples.clear();}
 else if(line=="PC:PING"){if(PcLink::active.load())PcService::heartbeat=millis();}
 else if(line.startsWith("PC:RATE:")){String value=line.substring(8);unsigned rate=value.toInt();if(value==String(rate)&&rate>=20&&rate<=1000)PcService::interval=rate;}
 return true;
}
void pcTick(){
 using namespace PcService;
 if(!PcLink::active.load())return;
 if(millis()-heartbeat>8000){PcLink::active=false;samples.clear();return;}
 if(hello){Packet p;head(p,"hello");p.fmt(",\"proto\":1,\"fw\":\"%s\",\"ui\":\"%s\",\"signals\":%u,\"interval\":%u",PRODUCT_VERSION,PRODUCT_UI_LABEL,SIGNAL_COUNT,interval);p.put(",\"uiObserved\":");p.json(pcUiObserved.c_str());p.fmt(",\"uiCompatible\":%u",uiSession.compatible?1:0);if(send(p))hello=false;return;}
 if(initial){for(unsigned i=0;i<SIGNAL_COUNT;++i)capture(i,readings[i].value,readings[i].valid,readings[i].at);initial=false;}
 if(millis()-scanAt>=50){for(unsigned i=0;i<SIGNAL_COUNT;++i){auto&v=readings[i];if(v.valid!=seenValid[i]||(demoActive.load()&&(v.at!=seenAt[i]||v.value!=seenValue[i])))capture(i,v.value,v.valid,v.at);}scanAt=millis();}
 if(meta<SIGNAL_COUNT){catalog();return;}
 if(recorderPcSend())return;
 for(unsigned i=0;i<6;++i){unsigned slot=schedulerSlot++%6;bool wrote=slot==0||slot==3?values():slot==1?logs():slot==2?state():slot==4?race():diagnostics();if(wrote)return;}
}
