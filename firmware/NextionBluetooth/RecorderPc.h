#pragma once
Recorder::State recorderCatalog;
bool recorderCommand(const String&line){
 if(!line.startsWith("PC:REC:")&&!line.startsWith("PC:TIME:"))return false;if(!PcLink::active.load())return true;
 if(line.startsWith("PC:TIME:")){String value=line.substring(8);uint32_t t=strtoul(value.c_str(),nullptr,10);if(value==String(t)&&t>=1700000000UL&&t<4102444800UL){Recorder::unixBase=t;Recorder::unixAt=millis();}return true;}
 if(line=="PC:REC:START"){Recorder::start();return true;}if(line=="PC:REC:STOP"){Recorder::stop();return true;}
 if(line=="PC:REC:LIST"){recorderCatalog=Recorder::cached;Recorder::catalogCursor=-2;return true;}if(line=="PC:REC:STATUS"){Recorder::statusAt=0;return true;}
 if(line.startsWith("PC:REC:GET:")){String args=line.substring(11);int colon=args.indexOf(':');if(colon<1)return true;String a=args.substring(0,colon),b=args.substring(colon+1);uint32_t id=strtoul(a.c_str(),nullptr,10),offset=strtoul(b.c_str(),nullptr,10);if(a!=String(id)||b!=String(offset)||!id||offset>DriveRec::HEADER_SIZE+DriveRec::RECORD_SIZE*(DriveRec::MAX_RECORDS+1))return true;Recorder::Job j;j.op=Recorder::GET;j.duration=Recorder::pcEpoch.load();j.id=id;j.index=offset;Recorder::submit(j);return true;}
 return true;
}
bool recorderPcSend(){
 using namespace Recorder;using namespace PcService;
 if(millis()-Recorder::statusAt>=1000||!Recorder::statusAt){Packet p;head(p,"rec_status");p.fmt(",\"ready\":%u,\"active\":%u,\"id\":%lu,\"count\":%u,\"retainedMs\":%lu,\"elapsedMs\":%lu,\"used\":%lu,\"interval\":2500,\"limitMs\":1800000,\"dropped\":%lu,\"message\":",cached.ready,cached.active,(unsigned long)cached.activeId,cached.count,(unsigned long)cached.totalMs,(unsigned long)(cached.active?millis()-began:0),(unsigned long)cached.used,(unsigned long)dropped);p.json(cached.message);if(send(p)){Recorder::statusAt=millis();return true;}return false;}
 Reply reply;if(replies&&xQueuePeek(replies,&reply,0)==pdTRUE){Packet p;head(p,reply.kind);p.put(reply.body);if(send(p)){xQueueReceive(replies,&reply,0);return true;}return false;}
 if(catalogCursor==-2){Packet p;head(p,"rec_begin");p.fmt(",\"revision\":%lu",(unsigned long)recorderCatalog.revision);if(send(p)){catalogCursor=0;listRevision=recorderCatalog.revision;return true;}return false;}
 if(catalogCursor>=0){Packet p;if((unsigned)catalogCursor>=recorderCatalog.count){head(p,"rec_end");p.fmt(",\"revision\":%lu",(unsigned long)listRevision);if(send(p)){catalogCursor=-1;return true;}return false;}head(p,"rec_item");auto&s=recorderCatalog.rows[catalogCursor];p.fmt(",\"revision\":%lu,\"id\":%lu,\"durationMs\":%lu,\"unixTime\":%lu,\"samples\":%u,\"channels\":%u,\"sim\":%u,\"active\":%u,\"reason\":%u",(unsigned long)listRevision,(unsigned long)s.id,(unsigned long)s.duration,(unsigned long)s.unixTime,s.samples,s.channels,s.sim,s.active,s.reason);if(send(p)){++catalogCursor;return true;}}
 return false;
}
