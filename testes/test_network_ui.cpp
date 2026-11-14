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
using String=std::string;
namespace NetworkJobs {
 enum Kind{Scan,Connect,Json,FileDownload,Inspect,VerifyFiles};
 inline std::atomic<unsigned> freed{0};
 struct Request{uint32_t ticket=0;Kind kind=Json;String token;std::atomic<bool>cancel{false};std::atomic<unsigned>step{0};std::atomic<uint32_t>bytes{0};uint32_t total=0;~Request(){freed++;}};
 struct Q{std::deque<Request*>items;std::mutex mutex;bool full=false;};inline Q in,done;inline Q*incoming=&in,*completed=&done;
}
constexpr int pdTRUE=1;
int xQueueReceive(NetworkJobs::Q*q,NetworkJobs::Request**r,int){std::lock_guard<std::mutex>lock(q->mutex);if(q->items.empty())return 0;*r=q->items.front();q->items.pop_front();return 1;}
int xQueueSend(NetworkJobs::Q*q,NetworkJobs::Request**r,int){std::lock_guard<std::mutex>lock(q->mutex);if(q->full)return 0;q->items.push_back(*r);return 1;}
unsigned networkOutstanding=0;NetworkGate networkGate;NetworkJobs::Request*networkRequest=nullptr;unsigned networkUiStep=0;uint32_t networkUiAt=0;bool working=false;
enum Screen{Progress,Home};Screen screen=Progress;String progressMessage="Test";unsigned errors=0,buttons=0,touches=0;std::vector<uint32_t>accepted;
struct Prefs{String getString(const char*,const char*){return "fixture";}unsigned getUChar(const char*,unsigned){return 0;}}settings;
struct Port{void flush(){}}display;struct Log{template<class...T>void printf(const char*,T...){}}Serial;
void showError(const String&){errors++;}void button(int,int,int,int,const char*){buttons++;}void progress(const String&,uint32_t=0,uint32_t=0){}
void acceptNetworkResult(NetworkJobs::Request&r){accepted.push_back(r.ticket);}
uint32_t millis(){return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();}
bool submitNetwork(NetworkJobs::Request*r){
 if(networkRequest)networkRequest->cancel=true;r->ticket=networkGate.start();r->token=settings.getString("token","");
 if(!NetworkJobs::incoming||xQueueSend(NetworkJobs::incoming,&r,0)!=pdTRUE){delete r;networkGate.cancel();working=false;showError("Rede ocupada. Tente novamente em instantes.");return false;}
 networkOutstanding++;networkRequest=r;networkUiStep=0;networkUiAt=0;
 if(screen==Progress&&SdPolicy::canExit((SdPolicy::Phase)settings.getUChar("phase",0))){auto box=RecoveryLayout::ChangeNetwork;button(box.x,box.y,box.w,box.h,"Trocar rede");}
 display.flush();Serial.printf("OTA UI: pedido=%lu tipo=%u enfileirado\n",(unsigned long)r->ticket,(unsigned)r->kind);return true;
}
void networkTick(){
 NetworkJobs::Request*r=nullptr;
 if(NetworkJobs::completed)while(xQueueReceive(NetworkJobs::completed,&r,0)==pdTRUE){if(networkOutstanding)networkOutstanding--;bool current=r==networkRequest&&networkGate.finish(r->ticket);if(r==networkRequest)networkRequest=nullptr;if(current&&!r->cancel.load())acceptNetworkResult(*r);delete r;}
 r=networkRequest;if(!r||!networkGate.current(r->ticket))return;
 uint32_t now=millis();if(now-networkUiAt<200)return;networkUiAt=now;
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
 networkGate.ticket=0xffffffff;auto id=networkGate.start();assert(id==1&&!networkGate.finish(0xffffffff)&&networkGate.finish(1)&&!networkGate.finish(1));
 printf("Actual UI dispatcher: touches processed while slow response pending; stale/cancelled results discarded; full queue and ticket rollover passed (%u touches).\n",touches);
}
