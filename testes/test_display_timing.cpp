#include <cassert>
#include <stdio.h>
#include "../recovery/DriveRecovery/DisplayTiming.h"
using namespace DisplayTiming;
int main(){FrameReader reader;int x=0,y=0;bool down=false;uint8_t page=0;uint8_t number[]={0x71,0x67,0x66,0,0,255,255,255};for(auto b:number)assert(reader.feed(b,x,y,down,page)==FrameReader::None);
 uint8_t touch[]={0x67,0,0x66,0,0x71,0,255,255,255};for(unsigned i=0;i<9;i++)assert(reader.feed(touch[i],x,y,down,page)==(i==8?FrameReader::Touch:FrameReader::None));assert(x==102&&y==113&&!down);
 uint8_t ack[]={0x66,45,255,255,255};for(unsigned i=0;i<5;i++)assert(reader.feed(ack[i],x,y,down,page)==(i==4?FrameReader::Page:FrameReader::None));assert(page==45);
 Trace trace;trace.click(100);trace.command(110);trace.command(111);trace.endClick();assert(trace.submit(120,45));Sample sample;assert(!trace.ack(46,sample));assert(trace.ack(45,sample)&&sample.at==100&&sample.commands==2&&!trace.ack(45,sample));
 for(unsigned i=0;i<8;i++){trace.command(200+i);assert(trace.submit(210+i,40));}trace.command(300);assert(!trace.submit(301,40));assert(trace.submit(12000,40));assert(trace.ack(40,sample)&&sample.commands==1);
 trace.click(0xfffffff0);trace.command(0xfffffff5);trace.endClick();assert(trace.submit(5,42));assert(trace.ack(42,sample)&&uint32_t(10-sample.at)==26);
 puts("Display timing: mixed page/touch/numeric frames, coordinate bytes equal to headers, nonblocking FIFO, wrong-page replies, full queue recovery and clock rollover passed.");}
