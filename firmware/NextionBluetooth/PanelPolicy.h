#pragma once
#include <stdint.h>
// Desconhecido nao significa ausente. Uma nova selecao real exige PID confirmado.
enum { PANEL_SENSOR_OFFLINE=0, PANEL_SENSOR_PENDING=1, PANEL_SENSOR_AVAILABLE=2, PANEL_SENSOR_UNSUPPORTED=3 };
static unsigned panelSensorState(unsigned index,unsigned count,int session,uint32_t known,uint32_t available){
 if(index>=count)return PANEL_SENSOR_UNSUPPORTED;
 if(!session)return PANEL_SENSOR_OFFLINE;
 uint32_t bit=1UL<<index;
 if(!(known&bit))return PANEL_SENSOR_PENDING;
 return available&bit?PANEL_SENSOR_AVAILABLE:PANEL_SENSOR_UNSUPPORTED;
}
static int panelSensorCanToggle(unsigned state,int selected){
 return selected||state==PANEL_SENSOR_OFFLINE||state==PANEL_SENSOR_AVAILABLE;
}
// Page 0 so permanece visivel durante uma sessao se foi aberta pelos Ajustes.
static int panelConnectionRedirect(int target,int session,int explicitAccess){return target==0&&session&&!explicitAccess;}
static int panelRepairDue(uint32_t now,uint32_t previous){return (uint32_t)(now-previous)>=1000U;}
