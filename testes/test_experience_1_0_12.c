#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../firmware/NextionBluetooth/PanelExperience.h"
#include "../firmware/NextionBluetooth/AlertPoll.h"
#include "../firmware/NextionBluetooth/RacingPoll.h"
#include "../firmware/NextionBluetooth/ShiftLights.h"
#include "../firmware/NextionBluetooth/DecimalMark.h"
static void inputAt(AlertInput *in,uint32_t now){
 in->now=now;in->session=12;in->known=in->available=in->valid=ALL_SIGNAL_MASK;in->reading=in->connected=1;
 for(unsigned i=0;i<SIGNAL_COUNT;++i)in->at[i]=now;
}
static void step(AlertRuntime *e,AlertHistory *h,AlertRule *r,AlertInput *in,uint32_t now){inputAt(in,now);in->lastDataAt=now;alertEvaluate(e,h,r,in);}
int main(void){
 AlertRule r[ALERT_COUNT];alertDefaults(r);assert(alertRulesValid(r)&&!alertWatchMask(r));
 for(unsigned i=0;i<ALERT_COUNT;++i){assert(!r[i].enabled);assert(r[i].severity==1);}
 r[3].enabled=r[4].enabled=1;r[3].limit=r[4].limit;assert(!alertRulesValid(r));alertDefaults(r);
 AlertRuntime e={0};AlertHistory h;alertHistoryInit(&h);AlertInput in={0};in.expected=1;in.values[2]=106;r[0].enabled=1;
 step(&e,&h,r,&in,1000);assert(!alertActiveCount(&e));
 step(&e,&h,r,&in,2000);assert(!alertActiveCount(&e));
 in.now=3000;alertEvaluate(&e,&h,r,&in);assert(!alertActiveCount(&e)); // a mesma amostra não confirma
 step(&e,&h,r,&in,3100);assert(alertActiveCount(&e)==1&&h.count==1&&h.rows[0].peak==106);
 uint32_t id=h.rows[0].id;alertAcknowledge(&e,&h,0);assert(e.states[0].active&&e.states[0].ack&&h.rows[0].ack);
 in.values[2]=104;step(&e,&h,r,&in,3200);assert(e.states[0].active); // histerese
 in.valid=0;in.now=3300;alertEvaluate(&e,&h,r,&in);assert(e.states[0].active&&e.states[0].uncertain);
 in.values[2]=102;step(&e,&h,r,&in,3400);assert(!e.states[0].active&&!h.rows[0].active&&h.rows[0].id==id);
 assert(h.rows[0].duration==300);
 // Sem suporte ou dados vencidos: nenhum novo disparo.
 in.values[2]=150;inputAt(&in,10000);in.available=0;alertEvaluate(&e,&h,r,&in);
 inputAt(&in,20000);in.available=0;alertEvaluate(&e,&h,r,&in);assert(h.count==1&&!e.states[0].active);
 inputAt(&in,30000);in.at[2]=1;alertEvaluate(&e,&h,r,&in);assert(!e.states[0].pending);
 // Minimo de tensão registra o menor pico; reconhecimento não encerra a condição.
 alertDefaults(r);memset(&e,0,sizeof(e));alertHistoryInit(&h);r[3].enabled=1;in.values[8]=1100;
 step(&e,&h,r,&in,40000);step(&e,&h,r,&in,42000);assert(e.states[3].active);
 in.values[8]=1000;step(&e,&h,r,&in,43000);assert(h.rows[0].peak==1000);
 in.values[8]=1170;step(&e,&h,r,&in,44000);assert(e.states[3].active);
 in.values[8]=1180;step(&e,&h,r,&in,45000);assert(!e.states[3].active);
 // Sem dados só pode disparar depois que a leitura foi armada.
 alertDefaults(r);memset(&e,0,sizeof(e));alertHistoryInit(&h);r[7].enabled=1;
 in.expected=0;inputAt(&in,100000);in.lastDataAt=1000;alertEvaluate(&e,&h,r,&in);assert(!e.states[7].pending);
 in.expected=1;inputAt(&in,100100);in.connected=in.reading=0;alertEvaluate(&e,&h,r,&in);
 inputAt(&in,100600);in.connected=in.reading=0;alertEvaluate(&e,&h,r,&in);assert(e.states[7].active);
 in.lastDataAt=100600;inputAt(&in,100700);alertEvaluate(&e,&h,r,&in);assert(!e.states[7].active);
 // Tensão alta e recuperação com margem independente da mínima.
 alertDefaults(r);memset(&e,0,sizeof(e));alertHistoryInit(&h);r[4].enabled=1;in.expected=1;in.values[8]=1600;
 step(&e,&h,r,&in,102000);step(&e,&h,r,&in,104000);assert(e.states[4].active&&h.rows[0].peak==1600);
 in.values[8]=1480;step(&e,&h,r,&in,105000);assert(e.states[4].active);
 in.values[8]=1470;step(&e,&h,r,&in,106000);assert(!e.states[4].active);
 // Todos simultaneamente e prioridade: crítico prevalece, inclusive depois de reconhecido.
 alertDefaults(r);memset(&e,0,sizeof(e));alertHistoryInit(&h);memset(&in,0,sizeof(in));in.expected=1;
 for(unsigned i=0;i<ALERT_COUNT;++i)r[i].enabled=1;
 // Tensao mínima e máxima não podem ser verdadeiras ao mesmo tempo: testa sete alertas, depois o máximo.
 r[4].enabled=0;r[2].severity=2;in.values[2]=150;in.values[3]=160;in.values[15]=220;in.values[8]=1000;in.values[0]=7000;in.values[1]=150;
 inputAt(&in,110000);in.lastDataAt=100000;alertEvaluate(&e,&h,r,&in);
 inputAt(&in,112000);alertEvaluate(&e,&h,r,&in);assert(alertActiveCount(&e)==7&&alertPriority(&e,r)==2);
 alertAcknowledge(&e,&h,-1);assert(alertPriority(&e,r)==2);
 alertEndAll(&e,&h,113000,2);assert(!alertActiveCount(&e));for(unsigned i=0;i<h.count;++i)assert(!h.rows[i].active);
 // Um alerta longo permanece no histórico mesmo com mais ocorrências do que vagas.
 alertDefaults(r);memset(&e,0,sizeof(e));alertHistoryInit(&h);memset(&in,0,sizeof(in));in.expected=1;r[0].enabled=r[5].enabled=1;in.values[2]=150;
 step(&e,&h,r,&in,200000);step(&e,&h,r,&in,202000);assert(e.states[0].active);uint32_t persistent=e.states[0].recordId;
 for(unsigned k=0;k<80;++k){uint32_t t=205000+k*1000;in.values[0]=7000;step(&e,&h,r,&in,t);step(&e,&h,r,&in,t+300);in.values[0]=5000;step(&e,&h,r,&in,t+400);}
 assert(h.count==ALERT_HISTORY_MAX&&alertRecord(&h,persistent)&&alertRecord(&h,persistent)->active);
 alertHistorySeal(&h);assert(alertHistoryValid(&h));h.rows[0].peak^=1;assert(!alertHistoryValid(&h));h.rows[0].peak^=1;
 // O contador passa por 0xffffffff sem usar zero nem duplicar um ID ainda presente.
 h.nextId=0xffffffffU;in.values[0]=7000;step(&e,&h,r,&in,400000);step(&e,&h,r,&in,400300);assert(h.rows[0].id==0xffffffffU);
 in.values[0]=5000;step(&e,&h,r,&in,400500);in.values[0]=7000;step(&e,&h,r,&in,401000);step(&e,&h,r,&in,401300);assert(h.rows[0].id&&h.rows[0].id!=persistent);
 alertHistorySeal(&h);assert(alertHistoryValid(&h));
 // Configuração por perfil / rascunho de prévia / restauração não apaga alertas.
 ExperienceStore store;experienceInit(&store);experienceSeal(&store);assert(experienceValid(&store));
 ExperienceStore original=store;PanelExperience draft=store.slots[0];draft.accent=2;draft.day=70;draft.night=20;draft.nightMode=1;draft.compact=1;draft.shiftRpm=8000;
 draft.alerts[2].enabled=1;draft.alerts[2].limit=170;assert(experienceEntryValid(&draft));assert(!memcmp(&store,&original,sizeof(store)));
 experienceAppearanceDefaults(&draft);assert(draft.alerts[2].enabled&&draft.alerts[2].limit==170);
 unsigned ids[SIGNAL_COUNT];uint32_t mask=(1UL<<12)-1;assert(experienceList(&draft,mask,ids)==12);
 assert(experienceMove(&draft,mask,5,1));assert(experienceList(&draft,mask,ids)==12&&ids[5]==6&&ids[6]==5);
 assert(!experienceMove(&draft,mask,0,-1));store.slots[0]=draft;experienceSeal(&store);assert(experienceValid(&store));
 assert(store.slots[1].alerts[2].enabled==0);store.slots[0].order[1]=store.slots[0].order[0];experienceSeal(&store);assert(!experienceValid(&store));
 // O perfil editado muda sua seleção sem perder nome nem alterar o outro.
 ProfileStore profiles;profilesInit(&profiles);assert(profileSave(&profiles,0,"DIARIO",3));assert(profileSave(&profiles,1,"TURBO",(1UL<<2)));
 assert(profileSetSignals(&profiles,1,(1UL<<15)|(1UL<<3)));assert(!strcmp(profiles.slots[1].name,"TURBO"));assert(profiles.slots[0].mask==3);
 profilesSeal(&profiles);ProfileStore rebooted=profiles;assert(profilesValid(&rebooted)&&rebooted.slots[1].mask==((1UL<<15)|(1UL<<3)));
 assert(!profileSetSignals(&profiles,5,3)&&!profileSetSignals(&profiles,0,0)&&!profileSetSignals(&profiles,0,ALL_SIGNAL_MASK));
 for(unsigned height=26;height<=104;height+=2){unsigned width=height/5;DecimalMark m=decimalMarkGeometry(width,height);assert(m.w>=2&&m.h>=2&&m.x+m.w<=width&&m.y+m.h<height&&m.tailY<height);}
 // Seis luzes com limites de troca personalizados e histerese.
 for(unsigned maximum=2000;maximum<=12000;maximum+=500){unsigned level=0;for(unsigned k=1;k<=6;++k){unsigned rpm=k*maximum/6;level=shiftLevelFor(level,rpm,1,maximum);assert(level==k);assert(shiftLevelFor(level,rpm-40,1,maximum)==k);}assert(shiftLevelFor(6,1000,0,maximum)==0);}
 // Alertas ocultos não removem velocidade do lote CAN; fallback individual usa no máximo 10%.
 unsigned extra=0;
 for(int batch=0;batch<2;++batch){PollPlan plan;pollReset(&plan);extra=0;
  for(unsigned seq=0;seq<4000;++seq){unsigned out[6];unsigned base=racingChoose(ALL_SIGNAL_MASK,seq,batch,out);unsigned n=alertRacingPoll(&plan,((1UL<<2)|(1UL<<3)|(1UL<<8)|(1UL<<15)),ALL_SIGNAL_MASK,seq*50,seq,batch,out,base);
   assert(n>=1&&n<=6);for(unsigned a=0;a<n;++a){assert(out[a]<SIGNAL_COUNT);for(unsigned b=0;b<a;++b)assert(out[a]!=out[b]);pollMark(&plan,out[a],seq*50);}
   if(batch&&seq%50!=49){assert(out[0]==1&&out[1]==0);}
   if(!batch&&(out[0]!=0&&out[0]!=1&&out[0]!=5))++extra;
  }if(!batch)assert(extra<=400);
 }
 assert((alertPollMask(1UL<<15)&((1UL<<7)|(1UL<<28)))==((1UL<<7)|(1UL<<28)));
 // Estresse de ciclo de vida e rollover de millis: todo ativo mantém seu registro.
 alertDefaults(r);for(unsigned i=0;i<ALERT_COUNT;++i)r[i].enabled=1;
 memset(&e,0,sizeof(e));alertHistoryInit(&h);memset(&in,0,sizeof(in));uint32_t random=0x19371012,now=0xffff0000U;
 for(unsigned trial=0;trial<50000;++trial){
  random=random*1664525U+1013904223U;now+=50+(random%150);inputAt(&in,now);
  in.expected=(random%31)!=0;in.connected=(random%17)!=0;in.reading=(random%19)!=0;in.valid=random&ALL_SIGNAL_MASK;in.lastDataAt=now-(random%10000);
  in.values[2]=90+(random%40);in.values[3]=100+(random%60);in.values[15]=random%230;in.values[8]=1000+(random%650);in.values[0]=random%9000;in.values[1]=random%180;
  alertEvaluate(&e,&h,r,&in);assert(h.count<=ALERT_HISTORY_MAX&&alertActiveCount(&e)<=ALERT_COUNT);
  for(unsigned j=0;j<ALERT_COUNT;++j)if(e.states[j].active){AlertRecord *rec=alertRecord(&h,e.states[j].recordId);assert(rec&&rec->active&&rec->rule==j);}
  if(trial%64==0){alertHistorySeal(&h);assert(alertHistoryValid(&h));}
 }
 printf("PASS 1.0.12: limites, duas amostras, histerese, pico, reconhecimento, expiracao, sem PID, perda de dados, prioridade, 80 ocorrencias/24 vagas, rollover/CRC, perfis/previa/ordem, luzes 2000..12000 RPM 8000 consultas Racing e 50000 ciclos com rollover.\n");
 return 0;
}
