#include <fstream>
#include <iterator>
#include <filesystem>
#include "dtc_mock_sdk/dtc_mock.h"
#include "../firmware/NextionBluetooth/DtcLibrary.cpp"
uint16_t code(const char*s){unsigned x=0;sscanf(s+1,"%x",&x);return (strchr("PCBU",s[0])-"PCBU")<<14|x;}
void work(){workerContext=true;DtcLibrary::work();workerContext=false;}
void drain(){for(unsigned i=0;i<20;i++)work();}
int main(){
 std::ifstream f(std::filesystem::path(__FILE__).parent_path().parent_path()/"cartao/drive-dtc/library.bin",std::ios::binary);disk["/drive-dtc/library.bin"].assign(std::istreambuf_iterator<char>(f),{});prefStrings["drive-ota/dtcFile"]="/drive-dtc/wifi-active.bin";disk["/drive-dtc/wifi-active.bin"]=disk["/drive-dtc/library.bin"];disk.erase("/drive-dtc/library.bin");mountResults={false,true};DtcLibrary::begin();assert(ioCalls==0&&DtcLibrary::state()==DtcLibrary::Dormant);DtcDb::Result result;assert(!DtcLibrary::lookup(code("P0171"),false,result)&&ioCalls==0);drain();assert(mounts==2&&mountClocks[0]==1000000&&mountClocks[1]==400000&&prefs["drive-ota/sdClock"]==400000);auto reads=ioCalls;assert(DtcLibrary::lookup(code("P0171"),false,result)&&result.status==DtcDb::Found&&result.portuguese&&reads==ioCalls);
 unsigned ford=0;for(unsigned i=1;i<DtcCatalog::ScopeCount;i++)if(!strcmp(DtcCatalog::Scopes[i],"FORD"))ford=i;assert(ford);assert(DtcLibrary::selectScope(ford));assert(!DtcLibrary::lookup(code("P1000"),false,result));DtcLibrary::selectScope(0);drain();assert(!DtcLibrary::lookup(code("P1000"),false,result));drain();assert(DtcLibrary::lookup(code("P1000"),false,result)&&result.status==DtcDb::NotFound); // old Ford request cannot populate new context
 DtcLibrary::selectScope(ford);assert(!DtcLibrary::lookup(code("P1000"),false,result));drain();assert(DtcLibrary::lookup(code("P1000"),false,result)&&result.status==DtcDb::Found&&result.scope==ford);
 assert(!DtcLibrary::lookup(code("P0171"),true,result));drain();assert(DtcLibrary::lookup(code("P0171"),true,result)&&!result.portuguese);
 DtcLibrary::retry();cardPresent=false;assert(!DtcLibrary::lookup(code("P0171"),false,result));drain();assert(DtcLibrary::state()==DtcLibrary::NoCard);auto attempts=mounts;for(unsigned i=0;i<20;i++)assert(DtcLibrary::lookup(i,false,result)&&result.status==DtcDb::Unavailable);drain();assert(mounts==attempts);
 cardPresent=true;DtcLibrary::retry();assert(!DtcLibrary::lookup(code("P0171"),false,result));drain();assert(DtcLibrary::lookup(code("P0171"),false,result)&&result.status==DtcDb::Found);
 DtcLibrary::selectScope(0);for(unsigned i=0;i<12;i++)DtcLibrary::lookup(code("P0100")+i,false,result);drain();assert(!DtcLibrary::lookup(code("P0300"),false,result));drain();assert(DtcLibrary::lookup(code("P0300"),false,result)&&result.status==DtcDb::Found);
 DtcLibrary::selectScope(0);readFault=true;assert(!DtcLibrary::lookup(code("P0420"),false,result));drain();assert(DtcLibrary::state()==DtcLibrary::ReadFailed);readFault=false;DtcLibrary::retry();assert(!DtcLibrary::lookup(code("P0420"),false,result));drain();assert(DtcLibrary::lookup(code("P0420"),false,result)&&result.status==DtcDb::Found);
 assert(!DtcLibrary::selectScope(DtcCatalog::ScopeCount));assert(ioCalls>0);auto before=DtcLibrary::contextRevision();DtcLibrary::unavailable();DtcLibrary::retry();assert(DtcLibrary::state()==DtcLibrary::ReadFailed&&DtcLibrary::contextRevision()>before);assert(DtcLibrary::lookup(code("P0171"),false,result)&&result.status==DtcDb::Unavailable);
 puts("Actual async SD service: display lookup performs no card IO, bounded cache/queue, original/PT, stale context replies discarded, missing card does not trigger repeated mounts, explicit retry recovers, cache pressure preserves progress. One FAT handle, bounded initial mount recovery at 400 kHz, persisted clock, Wi-Fi active path, read-fault retry. No extra task.");
}
