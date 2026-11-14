#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string>
#include <deque>
#include <mutex>
#include <thread>
#include <chrono>
#include <vector>
#include <atomic>
#include "../recovery/DriveRecovery/NetworkGate.h"
#include "../recovery/DriveRecovery/RecoveryLayout.h"
#include "../recovery/DriveRecovery/UpdatePolicy.h"
struct String:std::string{using std::string::string;String(const std::string&s):std::string(s){}String(unsigned n):std::string(std::to_string(n)){} };
namespace NetworkJobs {
 enum Kind{Scan,Connect,Json,FileDownload,Inspect,VerifyFiles};
 inline std::atomic<unsigned> freed{0};
 struct Request{uint32_t ticket=0;Kind kind=Json;String token;std::atomic<bool>cancel{false};std::atomic<unsigned>step{0};std::atomic<uint32_t>bytes{0};uint32_t total=0;~Request(){freed++;}};
 struct Q{std::deque<Request*>items;std::mutex mutex;bool full=false;};inline Q in,done;inline Q*incoming=&in,*completed=&done;
}
constexpr int pdTRUE=1;
int xQueueReceive(NetworkJobs::Q*q,NetworkJobs::Request**r,int){std::lock_guard<std::mutex>lock(q->mutex);if(q->items.empty())return 0;*r=q->items.front();q->items.pop_front();return 1;}
int xQueueSend(NetworkJobs::Q*q,NetworkJobs::Request**r,int){std::lock_guard<std::mutex>lock(q->mutex);if(q->full)return 0;q->items.push_back(*r);return 1;}
uint32_t networkStartedAt=0,busyPaintAt=0,busyLabelTicket=0;bool busyBadge=false,decorativeDrawing=false,nativeUi=true;constexpr unsigned MUTED=1,CARD=2,ORANGE=3,BORDER=4;unsigned drawings=0,labelDraws=0,numericDraws=0;String homeStatus;bool scanRequested=false;String pendingManifest;unsigned currentPhase=0;
unsigned networkOutstanding=0;NetworkGate networkGate;NetworkJobs::Request*networkRequest=nullptr;unsigned networkUiStep=0;uint32_t networkUiAt=0;bool working=false;
enum Screen{Progress,Home};Screen screen=Progress;String progressMessage="Test";unsigned errors=0,buttons=0,touches=0;std::vector<uint32_t>accepted;
struct Prefs{String getString(const char*,const char*){return "fixture";}unsigned getUChar(const char*,unsigned){return currentPhase;}}settings;
struct Port{void flush(){}}display;struct Log{template<class...T>void printf(const char*,T...){}}Serial;
void showError(const String&){errors++;}void button(int,int,int,int,const char*){buttons++;}void progress(const String&,uint32_t=0,uint32_t=0){}
void acceptNetworkResult(NetworkJobs::Request&r){accepted.push_back(r.ticket);}
uint32_t millis(){return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();}
void home(){screen=Home;}bool phase(SdPolicy::Phase p){currentPhase=(unsigned)p;return true;}
void cmd(const String&){drawings++;}void nText(const char*,const String&){numericDraws++;}void boxText(int,int,int,int,const String&,unsigned,unsigned,int,int){labelDraws++;}
void cancelNetwork(){if(networkRequest)networkRequest->cancel=true;networkGate.cancel();scanRequested=false;pendingManifest="";}
void cancelToHome(){auto stage=(SdPolicy::Phase)settings.getUChar("phase",0);if(!SdPolicy::canExit(stage))return;cancelNetwork();working=false;if(stage!=SdPolicy::Idle&&!phase(SdPolicy::Idle)){showError("Falha registrando cancelamento.");return;}homeStatus="Operacao cancelada. Voce pode buscar novamente.";home();}
void busyFeedback(uint32_t now){auto*r=networkRequest;if(!r||screen!=Progress)return;bool waiting=r->kind!=NetworkJobs::FileDownload||!r->bytes.load();decorativeDrawing=true;
 if(!waiting){if(busyBadge){boxText(316,152,144,20,"",MUTED,CARD,0,1);busyBadge=false;}decorativeDrawing=false;return;}
 if(now-busyPaintAt<200){decorativeDrawing=false;return;}busyPaintAt=now;uint32_t seconds=(now-networkStartedAt)/1000;
 if(nativeUi)nText("tPct",String(seconds));else boxText(316,80,144,72,String(seconds),ORANGE,CARD,2,1);
 if(busyLabelTicket!=r->ticket){boxText(316,152,144,20,"segundos",MUTED,CARD,0,1);busyLabelTicket=r->ticket;busyBadge=true;}
 cmd("fill 20,185,440,8,"+String(BORDER));unsigned x=20+((now-networkStartedAt)/40)%360;cmd("fill "+String(x)+",185,80,8,"+String(ORANGE));decorativeDrawing=false;
}
bool submitNetwork(NetworkJobs::Request*r){
 if(networkRequest)networkRequest->cancel=true;r->ticket=networkGate.start();r->token=settings.getString("token","");
 if(!NetworkJobs::incoming||xQueueSend(NetworkJobs::incoming,&r,0)!=pdTRUE){delete r;networkGate.cancel();working=false;showError("Rede ocupada. Tente novamente em instantes.");return false;}
 networkStartedAt=millis();busyPaintAt=0;busyLabelTicket=0;networkOutstanding++;networkRequest=r;networkUiStep=0;networkUiAt=0;
 if(screen==Progress&&SdPolicy::canExit((SdPolicy::Phase)settings.getUChar("phase",0))){auto box=RecoveryLayout::ChangeNetwork;button(box.x,box.y,box.w,box.h,"Trocar rede");}
 display.flush();Serial.printf("OTA UI: pedido=%lu tipo=%u enfileirado\n",(unsigned long)r->ticket,(unsigned)r->kind);return true;
}void networkTick(){
 NetworkJobs::Request*r=nullptr;
 if(NetworkJobs::completed)while(xQueueReceive(NetworkJobs::completed,&r,0)==pdTRUE){if(networkOutstanding)networkOutstanding--;bool current=r==networkRequest&&networkGate.finish(r->ticket);if(r==networkRequest)networkRequest=nullptr;if(current&&!r->cancel.load())acceptNetworkResult(*r);delete r;}
 r=networkRequest;if(!r||!networkGate.current(r->ticket))return;
 uint32_t now=millis();busyFeedback(now);if(now-networkUiAt<200)return;networkUiAt=now;
 if(r->kind==NetworkJobs::Connect){unsigned step=r->step.load();if(step!=networkUiStep){networkUiStep=step;progress(step==2?"Preparando conexao...":"Conectando ao Wi-Fi...");if(SdPolicy::canExit((SdPolicy::Phase)settings.getUChar("phase",0))){auto b=RecoveryLayout::ChangeNetwork;button(b.x,b.y,b.w,b.h,"Trocar rede");}}}
 if(r->kind==NetworkJobs::FileDownload&&r->step.load()!=networkUiStep){networkUiStep=r->step.load();progress("Tentando baixar novamente...");}
 if(r->kind==NetworkJobs::FileDownload&&r->bytes.load())progress(progressMessage,r->bytes.load(),r->total);
}

int main(){
 using namespace NetworkJobs;
 // Execute actual UI submit and result-delivery functions with a bounded fake queue.
 auto*old=new Request;assert(submitNetwork(old));auto*latest=new Request;assert(submitNetwork(latest));assert(old->cancel&&networkGate.current(latest->ticket));in.items.clear();
 uint32_t wanted=latest->ticket;std::thread slow([&](){std::this_thread::sleep_for(std::chrono::milliseconds(120));xQueueSend(&done,&old,0);std::this_thread::sleep_for(std::chrono::milliseconds(20));xQueueSend(&done,&latest,0);});
 auto start=std::chrono::steady_clock::now();while(std::chrono::steady_clock::now()-start<std::chrono::milliseconds(180)){networkTick();touches++;std::this_thread::yield();}slow.join();networkTick();assert(touches>50);assert(accepted.size()==1&&accepted[0]==wanted&&networkRequest==nullptr&&freed==2&&networkOutstanding==0);
 // Queue-full handling invalidates/cancels old work; late completion cannot replace the error screen.
 auto*prior=new Request;assert(submitNetwork(prior));in.items.clear();in.full=true;auto*rejected=new Request;assert(!submitNetwork(rejected));assert(errors==1&&!networkGate.busy&&prior->cancel);in.full=false;xQueueSend(&done,&prior,0);networkTick();assert(accepted.size()==1&&networkRequest==nullptr);
 // Explicit user cancellation while a response is already queued.
 auto*cancelled=new Request;assert(submitNetwork(cancelled));in.items.clear();assert(networkOutstanding==1);cancelled->cancel=true;networkGate.cancel();xQueueSend(&done,&cancelled,0);networkTick();assert(accepted.size()==1);
 // Visible activity is throttled, switches to actual percentage when bytes arrive.
 drawings=labelDraws=numericDraws=0;busyBadge=false;screen=Progress;auto*busy=new Request;assert(submitNetwork(busy));in.items.clear();networkStartedAt=1000;busyPaintAt=0;busyFeedback(3500);assert(numericDraws==1&&labelDraws==1&&drawings==2&&busyBadge&&!decorativeDrawing);busyFeedback(3550);assert(numericDraws==1&&drawings==2);busy->kind=FileDownload;busy->bytes=512;busyFeedback(3750);assert(!busyBadge&&labelDraws==2&&!decorativeDrawing);
 // Back cancels network without waiting; a completed stale response cannot reopen progress.
 currentPhase=5;working=true;cancelToHome();assert(screen==Home&&!working&&currentPhase==0&&busy->cancel&&!networkGate.busy);xQueueSend(&done,&busy,0);networkTick();assert(accepted.size()==1&&networkRequest==nullptr);
 // Critical flash phases cannot be cancelled by the same Back path.
 for(unsigned blocked:{2u,3u,6u,7u}){screen=Progress;currentPhase=blocked;working=true;cancelToHome();assert(screen==Progress&&working&&currentPhase==blocked);}
 networkGate.ticket=0xffffffff;auto id=networkGate.start();assert(id==1&&!networkGate.finish(0xffffffff)&&networkGate.finish(1)&&!networkGate.finish(1));
 printf("Actual UI dispatcher: touches processed while slow response pending; stale/cancelled results discarded; full queue and ticket rollover passed (%u touches).\n",touches);
}
