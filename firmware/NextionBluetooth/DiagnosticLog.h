#pragma once
#include <Arduino.h>
#include <stdarg.h>
class DiagnosticLog {
 public:
  static constexpr unsigned CAPACITY=96,WIDTH=64,ROWS=8;
  void write(const char *tag,const char *message);
  void format(const char *tag,const char *fmt,...);
  void clear();
  bool nextAfter(uint32_t after,char out[WIDTH],uint32_t &seq,uint32_t &lost);
  uint32_t revision();
  void snapshot(uint32_t requestedEnd,char out[ROWS][WIDTH],uint32_t &actualEnd,uint32_t &oldest,uint32_t &newest);
 private:
  portMUX_TYPE lock=portMUX_INITIALIZER_UNLOCKED;
  char lines[CAPACITY][WIDTH]={};
  uint32_t next=1,first=1,rev=0;
};
extern DiagnosticLog diagnosticLog;
