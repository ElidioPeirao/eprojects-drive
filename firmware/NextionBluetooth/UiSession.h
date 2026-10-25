#pragma once
#include <stdint.h>
#include <string.h>
typedef struct {int active,target;uint32_t token,at,probeAt,probeToken;uint8_t waiting,compatible,probe,permit;} UiSession;
static void uiInit(UiSession *u){memset(u,0,sizeof(*u));u->active=-1;u->target=0;}
static void uiRequest(UiSession *u,int target,uint32_t now){u->token=(u->token+1)&0x7fffffff;if(!u->token)u->token=1;u->target=target;u->active=-1;u->waiting=1;u->at=now;u->probe=u->permit=0;}
static int uiConfirm(UiSession *u,int page,uint32_t token){if(!u->compatible||!u->waiting||page!=u->target||token!=u->token)return 0;u->active=page;u->waiting=0;u->probe=u->permit=0;return 1;}
static int uiAction(const UiSession *u,uint32_t token){return u->compatible&&!u->waiting&&u->active>=0&&token==u->token;}
static void uiProbe(UiSession *u,uint32_t now){u->probe=1;u->permit=0;u->probeAt=now;u->probeToken=u->token;}
static int uiPhysical(UiSession *u,int page){
 if(!u->probe)return 0;u->probe=0;
 if(!u->compatible||u->waiting||u->probeToken!=u->token)return 0;
 if(page!=u->active){u->permit=0;return -1;}u->permit=1;return 1;
}
static int uiCanDraw(const UiSession *u){return u->compatible&&!u->waiting&&u->active>=0&&u->permit;}
static int uiProtectedPage(int p){return (p>=3&&p<=8)||p==11||p==13||p==14||p==16||p==17;}
static int uiRoute(int page,int session){if(page<0||page>39||page==19)return 0;return !session&&uiProtectedPage(page)?0:page;}
