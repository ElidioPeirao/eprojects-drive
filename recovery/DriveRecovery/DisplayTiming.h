#pragma once
#include <stdint.h>
namespace DisplayTiming {
struct FrameReader {
 uint8_t bytes[9]={};unsigned used=0,need=0;
 enum Event{None,Touch,Page,Overflow};
 Event feed(uint8_t b,int&x,int&y,bool&down,uint8_t&page){
  if(!used){need=b==0x67?9:b==0x66?5:b==0x71?8:b==0x65?7:b==0x24?4:0;if(!need)return None;bytes[used++]=b;return None;}
  bytes[used++]=b;if(used<need)return None;used=0;if(bytes[need-1]!=255||bytes[need-2]!=255||bytes[need-3]!=255)return None;
  if(bytes[0]==0x66){page=bytes[1];return Page;}if(bytes[0]==0x24)return Overflow;
  if(bytes[0]!=0x67||bytes[5]>1)return None;x=(bytes[1]<<8)|bytes[2];y=(bytes[3]<<8)|bytes[4];down=bytes[5];return x<480&&y<320?Touch:None;
 }
};
struct Sample{uint32_t at,commands;uint8_t page;};
struct Trace {
 Sample queue[8]={};unsigned head=0,size=0;bool dirty=false,clicked=false;uint32_t since=0,commands=0;
 void click(uint32_t now){clicked=true;since=now;dirty=false;commands=0;}
 void endClick(){clicked=false;}
 void command(uint32_t now){if(!dirty){if(!clicked)since=now;commands=0;dirty=true;}commands++;}
 bool submit(uint32_t now,uint8_t page){if(!dirty)return false;if(size&&now-queue[head].at>10000){head=size=0;}if(size==8)return false;queue[(head+size)%8]={since,commands,page};size++;dirty=false;clicked=false;return true;}
 bool ack(uint8_t page,Sample&sample){if(!size||queue[head].page!=page)return false;sample=queue[head];head=(head+1)%8;size--;return true;}
};
}
