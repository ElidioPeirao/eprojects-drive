#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include "../firmware/NextionBluetooth/PanelPolicy.h"
#include "../firmware/NextionBluetooth/Signals.h"
int main(void){
 unsigned cases=0;
 for(unsigned id=0;id<SIGNAL_COUNT;++id)for(int session=0;session<2;++session)for(int known=0;known<2;++known)for(int available=0;available<2;++available)for(int selected=0;selected<2;++selected){
  uint32_t bit=1UL<<id;unsigned state=panelSensorState(id,SIGNAL_COUNT,session,known?bit:0,available?bit:0);
  if(!session)assert(state==PANEL_SENSOR_OFFLINE);
  else if(!known)assert(state==PANEL_SENSOR_PENDING);
  else assert(state==(available?PANEL_SENSOR_AVAILABLE:PANEL_SENSOR_UNSUPPORTED));
  assert(!!panelSensorCanToggle(state,selected)==!!(selected||!session||(known&&available)));++cases;
 }
 assert(panelSensorState(30,30,0,0,0)==PANEL_SENSOR_UNSUPPORTED);
 for(int page=0;page<40;++page)for(int session=0;session<2;++session)for(int explicitAccess=0;explicitAccess<2;++explicitAccess){
  assert(!!panelConnectionRedirect(page,session,explicitAccess)==!!(page==0&&session&&!explicitAccess));++cases;
 }
 assert(!panelRepairDue(999,0)&&panelRepairDue(1000,0));
 assert(!panelRepairDue(300,0xfffffff0U)&&panelRepairDue(1000,0xfffffff0U));
 char value[24];signalFormat(7,90,value,sizeof(value));assert(!strcmp(value,"0.90"));
 signalFormat(7,0,value,sizeof(value));assert(!strcmp(value,"0.00"));
 signalFormat(15,-90,value,sizeof(value));assert(!strcmp(value,"-0.90"));
 signalFormat(0,870,value,sizeof(value));assert(!strcmp(value,"870"));
 signalFormat(2,90,value,sizeof(value));assert(!strcmp(value,"90"));
 printf("PASS: %u casos de suporte/rota; MAP 0.90, turbo -0.90, RPM 870 e reparo/rollover.\n",cases);
 return 0;
}
