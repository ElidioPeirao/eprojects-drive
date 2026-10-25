#pragma once
#include "Signals.h"
#include "PollPlan.h"
// CAN: velocidade e RPM no mesmo pedido (resposta cabe em um quadro CAN).
// Se lote for recusado, o leitor usa a escala individual sem misturar respostas.
static unsigned racingChoose(uint32_t available,unsigned seq,int batch,unsigned ids[POLL_BATCH_MAX]){
 unsigned speed=!!(available&(1UL<<1)),rpm=!!(available&1UL),throttle=!!(available&(1UL<<5));
 unsigned phase=seq%50;
 if(phase==49&&throttle){ids[0]=5;return 1;}
 if(batch&&speed&&rpm){ids[0]=1;ids[1]=0;return 2;}
 unsigned preferred=phase%5==4?0:1;
 if(available&(1UL<<preferred)){ids[0]=preferred;return 1;}
 if(speed){ids[0]=1;return 1;}if(rpm){ids[0]=0;return 1;}
 if(throttle){ids[0]=5;return 1;}return 0;
}
