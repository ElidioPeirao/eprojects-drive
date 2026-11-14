#pragma once
#include <stdint.h>
#include <stdlib.h>
typedef struct {uint8_t packet[9];unsigned used;int x,y,lastX,lastY;uint32_t began,lastSwipe,dragAt;uint8_t pressed,cooling,tapped,moved,longFired,longEvent;int tapX,tapY;} HmiGesture;
static void gestureDrag(HmiGesture *g,int x,int y,uint32_t now){
 if(g->pressed&&x>=0&&x<480&&y>=40&&y<270){g->lastX=x;g->lastY=y;g->dragAt=now;if(abs(x-g->x)>16||abs(y-g->y)>16)g->moved=1;}
}
// Recebe somente quadros 0x67 fora de comandos ASCII @...; valida terminador completo.
static int gestureByte(HmiGesture *g,uint8_t c,int panel,uint32_t now,int *direction){
 *direction=0;g->tapped=0;g->longEvent=0;
 if(!g->used){if(c!=0x67)return 0;g->packet[g->used++]=c;return 1;}
 g->packet[g->used++]=c;if(g->used<9)return 1;g->used=0;
 if(g->packet[6]!=255||g->packet[7]!=255||g->packet[8]!=255){g->pressed=0;return 1;}
 int x=(g->packet[1]<<8)|g->packet[2],y=(g->packet[3]<<8)|g->packet[4];
 if(!panel||g->packet[5]>1){g->pressed=0;return 1;}
 if(g->packet[5]){g->pressed=x<480&&(panel==2?(y>=0&&y<320):(y>=40&&y<270));g->x=g->lastX=x;g->y=g->lastY=y;g->began=now;g->dragAt=now;g->moved=0;g->longFired=0;return 1;}
 if(g->pressed){
  g->pressed=0;
  // Alguns Basic zeram as coordenadas no Release: usa a ultima posicao capturada a 50 ms.
  if(g->dragAt!=g->began&&now-g->dragAt<=250){x=g->lastX;y=g->lastY;}
  else if(panel==2&&g->y<40&&x==0&&y==0){x=g->x;y=g->y;} // Header tap on Basic releases that report 0,0.
  if(x>=480||(panel==2?(y<0||y>=320):(y<40||y>=270)))return 1;
  int dx=x-g->x,dy=y-g->y;uint32_t elapsed=now-g->began;
  if(g->longFired)return 1;
  if(!g->moved&&elapsed>=2000&&abs(dx)<=16&&abs(dy)<=16){g->longFired=g->longEvent=1;g->tapX=g->x;g->tapY=g->y;return 1;}
  if(elapsed>=50&&elapsed<=1500&&abs(dx)>=70&&abs(dy)<=60&&(!g->cooling||now-g->lastSwipe>=350)){
   *direction=dx<0?1:-1;g->lastSwipe=now;g->cooling=1;
  }else if(!g->moved&&elapsed>=20&&elapsed<=800&&abs(dx)<=16&&abs(dy)<=16){
   g->tapX=g->x;g->tapY=g->y;g->tapped=1;
  }
 }return 1;
}

// Exige coordenadas recentes do tmDrag; um Press perdido nao dispara sozinho.
static int gestureHold(HmiGesture *g,uint32_t now){
 if(!g->pressed||g->moved||g->longFired||now-g->began<2000||g->dragAt==g->began||now-g->dragAt>150)return 0;
 g->longFired=1;g->tapped=0;g->tapX=g->x;g->tapY=g->y;return 1;
}
static int gesturePressPacket(const HmiGesture *g){
 return !g->used&&g->packet[0]==0x67&&g->packet[5]==1&&g->packet[6]==255&&g->packet[7]==255&&g->packet[8]==255&&(((unsigned)g->packet[1]<<8)|g->packet[2])<480&&(((unsigned)g->packet[3]<<8)|g->packet[4])<320;
}
