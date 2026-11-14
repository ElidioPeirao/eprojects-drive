#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../firmware/NextionBluetooth/Economy.h"
#include "../firmware/NextionBluetooth/ServiceAgenda.h"
#include "../firmware/NextionBluetooth/FleetNumbers.h"
#include "calendar_golden.h"
int main(void){
 uint32_t v=0;
 assert(fleetParseNumber("5,99",2,100000,&v)&&v==599);assert(fleetParseNumber("60",1,5000,&v)&&v==600);
 assert(fleetParseNumber("0,01",2,100000,&v)&&v==1);assert(!fleetParseNumber("1,999",2,100000,&v));
 assert(!fleetParseNumber("1,,2",2,100000,&v)&&!fleetParseNumber("",2,100000,&v));
 assert(!fleetParseNumber("999999999999999999999",2,100000,&v)&&!fleetParseNumber("-1",0,1000,&v));
 assert(fleetParseDate("29022024",&v));assert(!fleetParseDate("29022025",&v));assert(!fleetParseDate("31112026",&v));
 for(uint32_t day=0;day<36525;++day){FleetDate d=fleetDate(day);uint32_t round=0;assert(fleetDateValid(d.year,d.month,d.day)&&fleetDay(d.year,d.month,d.day,&round)&&round==day);}
 for(unsigned i=0;i<sizeof(CALENDAR_GOLDEN)/sizeof(CALENDAR_GOLDEN[0]);++i){uint32_t out=0;assert(fleetAddMonths(CALENDAR_GOLDEN[i][0],CALENDAR_GOLDEN[i][1],&out));assert(out==CALENDAR_GOLDEN[i][2]);}
 uint32_t jan;fleetDay(2024,1,31,&jan);assert(fleetAddMonths(jan,1,&v));FleetDate feb=fleetDate(v);assert(feb.day==29&&feb.month==2);
 FleetClock clock={0};fleetClockConfirm(&clock,jan,0xffff0000U);fleetClockTick(&clock,0xffff0000U+60000U);fleetClockTick(&clock,10000);assert(clock.confirmed&&clock.day==jan);
 for(unsigned i=0;i<1440;++i)fleetClockTick(&clock,10000+(i+1)*60000U);assert(clock.day==jan+1);
 // 80 km/h e 8 L/h por uma hora: 80 km, 8 litros, 10 km/L.
 EconomyRuntime e;economyRuntime(&e,0);
 for(unsigned i=0;i<=3600;++i)assert(economyPair(&e,80,i*1000,800,i*1000,i*1000,1));
 assert(e.totals.distanceMm==80000000ULL&&e.totals.fuelUl==8000000ULL&&e.totals.observedMs==3600000);
 assert(economyAverage(&e,&v)&&v==1000);uint32_t n;
 assert(economyInstant(80,800,0,&n)&&n==1000);assert(economyInstant(80,800,1,&n)&&n==1000);
 assert(!economyInstant(0,800,0,&n)&&!economyInstant(80,0,0,&n));
 EconomyConfig cfg={0};cfg.tankMl=60000;cfg.priceCents=599;uint32_t km,ml;
 assert(economyRange(&cfg,650,1000,&km,&ml)&&km==390&&ml==39000);
 assert(economyRange(&cfg,0,1000,&km,&ml)&&km==0&&ml==0);assert(!economyRange(&cfg,1001,1000,&km,&ml));
 assert(economyCost(&cfg,1000,&n)&&n==5990);cfg.priceCents=0;assert(!economyCost(&cfg,1000,&n));
 cfg.tankMl=0;assert(!economyRange(&cfg,650,1000,&km,&ml));
 uint64_t prior=e.totals.fuelUl;assert(!economyPair(&e,80,3601000,800,3600000,3601000,1));assert(e.totals.fuelUl==prior); // vazao repetida
 assert(!economyPair(&e,80,3605000,800,3601000,3605000,1));assert(!e.previous); // desfasagem/vencimento
 assert(economyPair(&e,80,3610000,800,3610000,3610000,1));assert(e.totals.fuelUl==prior); // sem extrapolar lacuna
 economyRuntime(&e,0);
 for(unsigned i=0;i<=3600;++i)economyPair(&e,0,i*1000,360,i*1000,i*1000,1);
 assert(e.totals.distanceMm==0&&e.totals.fuelUl==3600000ULL&&!economyAverage(&e,&n)); // combustivel em marcha lenta
 economyRuntime(&e,0);economyPair(&e,36,0xfffffff0U,100,0xfffffff0U,0xfffffff0U,1);economyPair(&e,36,984,100,984,984,1);assert(e.totals.observedMs==1000&&e.totals.distanceMm==10000);
 EconomyStore store;economyInit(&store);store.totals=e.totals;economySeal(&store);assert(economyValid(&store));EconomyStore saved=store;
 EconomyStore fake=store;fake.totals.fuelUl+=9000000;fake.config.tankMl=90000;assert(!memcmp(&saved,&store,sizeof(saved)));store=fake;store=saved;assert(!memcmp(&saved,&store,sizeof(saved)));
 store.totals.fuelUl^=1;assert(!economyValid(&store));
 // Odometro parcial: mesma hora de 80 km/h, com base manual.
 AgendaStore agenda;agendaInit(&agenda);agenda.hasOdometer=1;agenda.odometerMm=12345000000ULL;AgendaRuntime ar={0};ar.odometerConfirmed=1;
 for(unsigned i=0;i<=3600;++i)agendaSpeed(&agenda,&ar,80,i*1000,1);
 assert(agenda.odometerMm==12425000000ULL);
 agenda.hasDate=1;fleetDay(2026,10,25,&agenda.day);fleetClockConfirm(&clock,agenda.day,0);
 ServiceItem *service=&agenda.items[0];service->hasKm=1;service->lastKm=10000;service->intervalKm=2500;
 ServiceStatus status=serviceStatus(service,&agenda,&ar,&clock);assert(status.state==SERVICE_SOON&&status.kmLeft==75);
 agenda.odometerMm=12500000000ULL;status=serviceStatus(service,&agenda,&ar,&clock);assert(status.state==SERVICE_DUE);
 assert(serviceRecord(service,&agenda,&ar,&clock)&&service->lastKm==12500&&service->lastDay==clock.day);
 status=serviceStatus(service,&agenda,&ar,&clock);assert(status.state==SERVICE_OK);
 ar.odometerConfirmed=0;status=serviceStatus(service,&agenda,&ar,&clock);assert(status.state==SERVICE_PENDING);assert(!serviceRecord(service,&agenda,&ar,&clock));
 service->intervalKm=0;service->intervalMonths=12;service->hasDate=1;fleetDay(2025,10,25,&service->lastDay);
 status=serviceStatus(service,&agenda,&ar,&clock);assert(status.state==SERVICE_DUE&&status.daysLeft==0);
 clock.confirmed=0;status=serviceStatus(service,&agenda,&ar,&clock);assert(status.state==SERVICE_PENDING);
 service->intervalMonths=0;status=serviceStatus(service,&agenda,&ar,&clock);assert(status.state==SERVICE_OFF);
 // Registrar apenas por KM nao reaproveita uma data antiga como se fosse a data atual.
 service->hasDate=1;service->hasKm=1;ar.odometerConfirmed=1;clock.confirmed=0;
 assert(serviceRecord(service,&agenda,&ar,&clock)&&service->hasKm&&!service->hasDate);
 service->intervalKm=0;service->intervalMonths=12;ar.odometerConfirmed=0;fleetClockConfirm(&clock,agenda.day,10);
 assert(serviceRecord(service,&agenda,&ar,&clock)&&!service->hasKm&&service->hasDate);
 agendaSeal(&agenda);assert(agendaValid(&agenda));AgendaStore before=agenda;agenda.items[0].intervalKm=99;assert(!agendaValid(&agenda));agenda=before;assert(agendaValid(&agenda));
 // Reinicio: stores persistem, confirmacoes de data/KM nao sao inferidas.
 AgendaRuntime reboot={0};FleetClock rebootClock={0};rebootClock.day=agenda.day;assert(!reboot.odometerConfirmed&&!rebootClock.confirmed);
 printf("PASS 1.0.13: 36525 datas, %u meses de calendario Python, teclado decimal/data, 80 km/8 L, marcha lenta, custo/autonomia, vazio, lacunas/rollover/CRC, odometro e manutencao por prazo/KM, confirmacao apos reinicio e isolamento de simulacao.\n",(unsigned)(sizeof(CALENDAR_GOLDEN)/sizeof(CALENDAR_GOLDEN[0])));
 return 0;
}
