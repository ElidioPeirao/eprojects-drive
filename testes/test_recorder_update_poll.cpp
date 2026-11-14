#include <atomic>
#include <cassert>
#include <cstdio>
std::atomic<bool>finalizationFailed{false};struct{bool active=false;}cached;bool pendingStart=false,closing=false;enum{UPDATE=7};unsigned polls=0,stops=0;void poll(){polls++;}void stop(int reason){assert(reason==UPDATE);stops++;closing=true;}
int prepareUpdate(){poll();if(finalizationFailed.load())return -1;if(!cached.active&&!pendingStart&&!closing)return 1;stop(UPDATE);return 0;}
int main(){assert(prepareUpdate()==1);cached.active=true;assert(prepareUpdate()==0&&closing&&polls==2);cached.active=false;assert(prepareUpdate()==0);closing=false;assert(prepareUpdate()==1);pendingStart=true;assert(prepareUpdate()==0);pendingStart=closing=false;finalizationFailed=true;assert(prepareUpdate()==-1);puts("Actual REC Wi-Fi finalization guard: ready, active, pending start, closing and failure polled without blocking the UI.");}
