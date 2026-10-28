#pragma once
#include "AlertEngine.h"
enum {EXPERIENCE_SLOTS=PROFILE_MAX+1,EXPERIENCE_FREE=PROFILE_MAX};
typedef struct {AlertRule alerts[ALERT_COUNT];uint16_t shiftRpm;uint8_t accent,day,night,nightMode,compact,order[SIGNAL_COUNT];uint8_t reserved[2];} PanelExperience;
typedef struct {uint32_t magic,version;PanelExperience slots[EXPERIENCE_SLOTS];uint32_t checksum;} ExperienceStore;
static uint16_t experienceAccent(unsigned index){static const uint16_t colors[]={64448,14047,2016,65535};return colors[index<4?index:0];}
static void experienceAppearanceDefaults(PanelExperience *p){p->accent=0;p->day=100;p->night=30;p->nightMode=p->compact=0;p->shiftRpm=6000;for(unsigned i=0;i<SIGNAL_COUNT;++i)p->order[i]=i;}
static void experienceDefaults(PanelExperience *p){memset(p,0,sizeof(*p));alertDefaults(p->alerts);experienceAppearanceDefaults(p);}
static int experienceEntryValid(const PanelExperience *p){
 if(p->accent>3||p->day<10||p->day>100||p->night<10||p->night>100||p->nightMode>1||p->compact>1||p->shiftRpm<2000||p->shiftRpm>12000||!alertRulesValid(p->alerts))return 0;
 uint32_t seen=0;for(unsigned i=0;i<SIGNAL_COUNT;++i){if(p->order[i]>=SIGNAL_COUNT||(seen&(1UL<<p->order[i])))return 0;seen|=1UL<<p->order[i];}return seen==ALL_SIGNAL_MASK;
}
static void experienceInit(ExperienceStore *s){memset(s,0,sizeof(*s));s->magic=0x44524558;s->version=2;for(unsigned i=0;i<EXPERIENCE_SLOTS;++i)experienceDefaults(&s->slots[i]);}
static void experienceSeal(ExperienceStore *s){s->checksum=driveHash(s,(unsigned)((uint8_t*)&s->checksum-(uint8_t*)s));}
static int experienceValid(const ExperienceStore *s){if(s->magic!=0x44524558||s->version!=2||s->checksum!=driveHash(s,(unsigned)((const uint8_t*)&s->checksum-(const uint8_t*)s)))return 0;for(unsigned i=0;i<EXPERIENCE_SLOTS;++i)if(!experienceEntryValid(&s->slots[i]))return 0;return 1;}
// Verify the old checksum before consuming one reserved byte for the new signal.
static int experienceLoad(ExperienceStore *s,ExperienceStore *old){
 if(old->version==2){if(!experienceValid(old))return 0;*s=*old;return 1;}
 if(old->version!=1||old->magic!=0x44524558||old->checksum!=driveHash(old,(unsigned)((uint8_t*)&old->checksum-(uint8_t*)old)))return 0;
 for(unsigned i=0;i<EXPERIENCE_SLOTS;++i){uint32_t seen=0;for(unsigned j=0;j<30;++j){unsigned id=old->slots[i].order[j];if(id>=30||(seen&(1UL<<id)))return 0;seen|=1UL<<id;}old->slots[i].order[30]=30;}
 old->version=2;experienceSeal(old);if(!experienceValid(old))return 0;*s=*old;return 1;
}
static unsigned experienceList(const PanelExperience *p,uint32_t mask,unsigned out[SIGNAL_COUNT]){unsigned n=0;for(unsigned i=0;i<SIGNAL_COUNT;++i){unsigned id=p->order[i];if(mask&(1UL<<id))out[n++]=id;}return n;}
static int experienceMove(PanelExperience *p,uint32_t mask,unsigned selected,int direction){
 unsigned ids[SIGNAL_COUNT],n=experienceList(p,mask,ids);int at=-1;for(unsigned i=0;i<n;++i)if(ids[i]==selected)at=i;
 if(at<0||at+direction<0||at+direction>=(int)n||!direction)return 0;
 unsigned a=0,b=0;for(unsigned i=0;i<SIGNAL_COUNT;++i){if(p->order[i]==selected)a=i;if(p->order[i]==ids[at+direction])b=i;}
 uint8_t temp=p->order[a];p->order[a]=p->order[b];p->order[b]=temp;return 1;
}
