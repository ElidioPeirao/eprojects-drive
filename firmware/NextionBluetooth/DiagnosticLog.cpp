#include "DiagnosticLog.h"
DiagnosticLog diagnosticLog;
void DiagnosticLog::write(const char *tag,const char *message) {
 uint32_t t=millis()/1000;
 do{
  char line[WIDTH]={};
  int n=snprintf(line,sizeof(line),"%02lu:%02lu:%02lu %-4s ",(unsigned long)(t/3600),(unsigned long)((t/60)%60),(unsigned long)(t%60),tag);
  unsigned pos=n<0?0:(unsigned)min(n,(int)WIDTH-1);
  while(*message&&pos<56){
   unsigned char c=*message++;line[pos++]=(c>=32&&c<=126&&c!='"'&&c!='\\')?c:' ';
  }
  line[pos]=0;
  portENTER_CRITICAL(&lock);
  memcpy(lines[(next-1)%CAPACITY],line,sizeof(line));++next;
  if(next-first>CAPACITY)first=next-CAPACITY;
  ++rev;
  portEXIT_CRITICAL(&lock);
 }while(*message);
}
void DiagnosticLog::format(const char *tag,const char *fmt,...) {
 char msg[160];va_list ap;va_start(ap,fmt);vsnprintf(msg,sizeof(msg),fmt,ap);va_end(ap);write(tag,msg);
}
void DiagnosticLog::clear(){portENTER_CRITICAL(&lock);first=next;++rev;portEXIT_CRITICAL(&lock);}
uint32_t DiagnosticLog::revision(){portENTER_CRITICAL(&lock);uint32_t v=rev;portEXIT_CRITICAL(&lock);return v;}
void DiagnosticLog::snapshot(uint32_t end,char out[ROWS][WIDTH],uint32_t &actualEnd,uint32_t &oldest,uint32_t &newest){
 portENTER_CRITICAL(&lock);
 oldest=first;newest=next-1;
 if(end==0||end>newest)end=newest;
 uint32_t minimum=min(newest,first+ROWS-1);
 if(end<minimum)end=minimum;
 actualEnd=end;
 uint32_t start=end>=ROWS?end-ROWS+1:1;
 for(unsigned row=0;row<ROWS;++row){
  uint32_t seq=start+row;
  if(seq>=first&&seq<next)memcpy(out[row],lines[(seq-1)%CAPACITY],WIDTH);
  else out[row][0]=0;
 }
 portEXIT_CRITICAL(&lock);
}

bool DiagnosticLog::nextAfter(uint32_t after,char out[WIDTH],uint32_t &seq,uint32_t &lost){
 portENTER_CRITICAL(&lock);
 uint32_t wanted=after+1;lost=0;
 if(!after)wanted=first;
 if(wanted<first){lost=first-wanted;wanted=first;}
 bool found=wanted<next;
 if(found){seq=wanted;memcpy(out,lines[(wanted-1)%CAPACITY],WIDTH);}else out[0]=0;
 portEXIT_CRITICAL(&lock);return found;
}
