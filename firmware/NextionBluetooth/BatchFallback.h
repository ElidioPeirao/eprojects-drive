#pragma once
#include <string.h>
#include <ctype.h>
// Owned by the radio task. Keep a rejected batch disabled across an automatic
// reconnect; a different adapter gets its own initial batch trial.
struct BatchFallback {
 char peer[18]={};bool rejected=false;
 void selectPeer(const char*value){
  char normalized[18]={};if(!value||strlen(value)!=17)return;
  for(unsigned i=0;i<17;i++)normalized[i]=(char)toupper((unsigned char)value[i]);
  if(strcmp(peer,normalized)){memcpy(peer,normalized,sizeof(peer));rejected=false;}
 }
 bool enable(unsigned protocol)const{return !rejected&&protocol>=6&&protocol<=9;}
 void reject(){rejected=true;}
};
