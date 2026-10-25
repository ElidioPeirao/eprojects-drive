#pragma once
#include <stdint.h>
#include <string.h>
typedef struct {
 char digits[9];unsigned used,failures;
 unsigned active,granted,blocked;
 uint32_t openedAt,grantedAt,blockedAt;
} UpdateAccess;
// PIN existe somente no ESP32; a HMI transmite apenas as teclas.
static int updatePinMatches(const char *s){return s&&strcmp(s,"1812")==0;}
static void updateClear(UpdateAccess *p){memset(p->digits,0,sizeof(p->digits));p->used=0;p->active=p->granted=0;}
static void updateOpen(UpdateAccess *p,uint32_t now){updateClear(p);p->active=1;p->openedAt=now;}
static int updateLocked(const UpdateAccess *p,uint32_t now){return p->blocked&&(uint32_t)(now-p->blockedAt)<30000;}
static unsigned updateRemaining(const UpdateAccess *p,uint32_t now){return updateLocked(p,now)?(30000-(uint32_t)(now-p->blockedAt)+999)/1000:0;}
static int updateDigit(UpdateAccess *p,char c,uint32_t now){
 if(!p->active||updateLocked(p,now)||c<'0'||c>'9'||p->used>=8)return 0;
 p->digits[p->used++]=c;p->digits[p->used]=0;return 1;
}
static void updateErase(UpdateAccess *p){if(p->active&&p->used)p->digits[--p->used]=0;}
static void updateResetDigits(UpdateAccess *p){memset(p->digits,0,sizeof(p->digits));p->used=0;}
static int updateSubmit(UpdateAccess *p,uint32_t now){
 if(!p->active||updateLocked(p,now))return 0;
 int ok=updatePinMatches(p->digits);updateResetDigits(p);
 if(ok){p->active=0;p->granted=1;p->grantedAt=now;p->failures=0;p->blocked=0;return 1;}
 if(++p->failures>=3){p->blocked=1;p->blockedAt=now;p->failures=0;}return 0;
}
static int updateGranted(const UpdateAccess *p,uint32_t now){return p->granted&&(uint32_t)(now-p->grantedAt)<30000;}
static int updateConsume(UpdateAccess *p,uint32_t now){int ok=updateGranted(p,now);updateClear(p);return ok;}
static int updateExpired(const UpdateAccess *p,uint32_t now){
 return (p->active&&(uint32_t)(now-p->openedAt)>=90000)||(p->granted&&!updateGranted(p,now));
}
