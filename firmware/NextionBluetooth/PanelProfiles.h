#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "Signals.h"
enum {PROFILE_MAX=6,PROFILE_NAME_MAX=16,PANEL_MAX=12};
typedef struct {char name[PROFILE_NAME_MAX+1];uint32_t mask;} PanelProfile;
typedef struct {uint32_t magic,version;PanelProfile slots[PROFILE_MAX];uint32_t checksum;} ProfileStore;
static uint32_t driveHash(const void *data,unsigned length){const uint8_t *p=(const uint8_t*)data;uint32_t h=2166136261UL;for(unsigned i=0;i<length;++i){h^=p[i];h*=16777619UL;}return h;}
static uint32_t panelMask(uint32_t mask){uint32_t out=0;unsigned n=0;for(unsigned i=0;i<SIGNAL_COUNT&&n<PANEL_MAX;++i)if(mask&(1UL<<i)){out|=1UL<<i;++n;}return out?out:DEFAULT_SIGNAL_MASK;}
static int profileName(const char *in,char out[PROFILE_NAME_MAX+1]){
 unsigned n=0;int space=1;memset(out,0,PROFILE_NAME_MAX+1);
 for(;*in;++in){char c=*in;if(c>='a'&&c<='z')c-=32;
  if(c==' '){if(!space&&n<PROFILE_NAME_MAX){out[n++]=' ';space=1;}continue;}
  if(!((c>='A'&&c<='Z')||(c>='0'&&c<='9')))return 0;
  if(n==PROFILE_NAME_MAX)return 0;out[n++]=c;space=0;
 }
 if(n&&out[n-1]==' ')out[--n]=0;return n>0;
}
static void profilesInit(ProfileStore *s){memset(s,0,sizeof(*s));s->magic=0x44525046;s->version=1;}
static int profileSave(ProfileStore *s,int slot,const char *name,uint32_t mask){
 char normalized[PROFILE_NAME_MAX+1];if(slot<0||slot>=PROFILE_MAX||!profileName(name,normalized)||!mask||signalCount(mask&ALL_SIGNAL_MASK)>PANEL_MAX)return 0;
 for(int i=0;i<PROFILE_MAX;++i)if(i!=slot&&!strcmp(s->slots[i].name,normalized))return 0;
 memset(&s->slots[slot],0,sizeof(PanelProfile));strcpy(s->slots[slot].name,normalized);s->slots[slot].mask=mask&ALL_SIGNAL_MASK;return 1;
}
static void profilesSeal(ProfileStore *s){s->checksum=driveHash(s,(unsigned)((uint8_t*)&s->checksum-(uint8_t*)s));}
static int profilesValid(const ProfileStore *s){
 if(s->magic!=0x44525046||s->version!=1||s->checksum!=driveHash(s,(unsigned)((const uint8_t*)&s->checksum-(const uint8_t*)s)))return 0;
 for(unsigned i=0;i<PROFILE_MAX;++i)if(s->slots[i].name[0]){
  char valid[PROFILE_NAME_MAX+1];if(s->slots[i].name[PROFILE_NAME_MAX]!=0||!profileName(s->slots[i].name,valid)||strcmp(valid,s->slots[i].name)||!s->slots[i].mask||s->slots[i].mask!=panelMask(s->slots[i].mask))return 0;
 }return 1;
}

static int profileSetSignals(ProfileStore *s,int slot,uint32_t mask){
 if(slot<0||slot>=PROFILE_MAX||!s->slots[slot].name[0]||!mask||(mask&~ALL_SIGNAL_MASK)||signalCount(mask)>PANEL_MAX)return 0;
 s->slots[slot].mask=mask;return 1;
}
