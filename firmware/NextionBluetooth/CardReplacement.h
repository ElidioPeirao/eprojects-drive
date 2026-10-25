#pragma once
#include "PanelProfiles.h"
#include "PanelExperience.h"
#include "PanelPolicy.h"
static int cardReplacementAllowed(uint32_t mask,unsigned oldId,unsigned newId,int session,uint32_t known,uint32_t available){
 if(!session||oldId>=SIGNAL_COUNT||newId>=SIGNAL_COUNT||!(mask&(1UL<<oldId)))return 0;
 if(oldId==newId)return 1;
 if(mask&(1UL<<newId))return 0;
 return panelSensorState(newId,SIGNAL_COUNT,session,known,available)==PANEL_SENSOR_AVAILABLE;
}
// Troca a posicao na permutacao completa; a ordem dos outros cartoes nao muda.
static int cardReplace(PanelExperience *p,uint32_t *mask,unsigned oldId,unsigned newId,int session,uint32_t known,uint32_t available){
 if(!mask||!p||!*mask||(*mask&~ALL_SIGNAL_MASK)||signalCount(*mask)>PANEL_MAX||!experienceEntryValid(p))return 0;
 if(!cardReplacementAllowed(*mask,oldId,newId,session,known,available))return 0;
 if(oldId==newId)return 1;
 unsigned a=0,b=0;for(unsigned i=0;i<SIGNAL_COUNT;++i){if(p->order[i]==oldId)a=i;if(p->order[i]==newId)b=i;}
 p->order[a]=(uint8_t)newId;p->order[b]=(uint8_t)oldId;
 *mask=(*mask&~(1UL<<oldId))|(1UL<<newId);return 1;
}
