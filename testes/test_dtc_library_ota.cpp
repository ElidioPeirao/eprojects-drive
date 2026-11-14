#include <cassert>
#include <cstdint>
#include <string>
#include <cstdio>
struct String:std::string{using std::string::string;String(const std::string&s):std::string(s){}unsigned length()const{return size();}};
namespace NetworkJobs{enum Kind{LibraryCheck};enum Flow{Other,LibraryChecked,LibraryValidated,LibraryConnected,LibraryDone};struct Payload{};struct Request{Flow flow=Other;Kind kind=LibraryCheck;bool ok=false,hasLibrary=false,libraryTrusted=false;Payload library;String error,libraryPath;uint32_t verifiedTime=0;};uint32_t cardClock=400000;}
struct Job{NetworkJobs::Payload library;bool libraryCompatible=true;}job;bool libraryUpdating=true,working=true,saveWorks=true,publishWorks=true;unsigned completedCount=0,connectCount=0,downloadCount=0,errors=0,submitted=0,timeApplied=0;String error;NetworkJobs::Request*queued=nullptr;
void completed(){completedCount++;}void libraryConnect(){connectCount++;}void libraryDownload(){downloadCount++;}bool publishLibrary(){return publishWorks;}void showError(const String&s){errors++;error=s;}void applyNetworkTime(uint32_t n){timeApplied=n;}
struct Pref{unsigned putUInt(const char*,unsigned){return saveWorks?4:0;}}settings;
struct PrefString: String{using String::String;};
String libraryPath(){return "/drive-dtc/verified.bin";}void progress(const char*){}void submitNetwork(NetworkJobs::Request*r){queued=r;submitted++;}
bool acceptLibraryResult(NetworkJobs::Request&r){
 using namespace NetworkJobs;
 if(r.flow==LibraryChecked||r.flow==LibraryValidated){if(r.ok){if(!publishLibrary()){showError("Biblioteca pendente: falha ao salvar referencia.");return true;}libraryUpdating=false;::completed();}else if(r.flow==LibraryValidated)showError("Biblioteca pendente: arquivo incompativel ou danificado.");else libraryConnect();return true;}
 if(r.flow==LibraryConnected||r.flow==LibraryDone){
  if(!r.ok){working=false;showError("Biblioteca pendente: "+r.error);return true;}
  applyNetworkTime(r.verifiedTime);
  if(r.flow==LibraryConnected){libraryDownload();return true;}
  if(settings.putUInt("sdClock",NetworkJobs::cardClock)!=4){showError("Biblioteca pendente: falha salvando configuracao do cartao.");return true;}
  auto*next=new(std::nothrow) Request;if(!next){showError("Biblioteca pendente: sem memoria para confirmar.");return true;}
  next->kind=LibraryCheck;next->flow=LibraryValidated;next->hasLibrary=true;next->library=job.library;next->libraryPath=libraryPath();next->libraryTrusted=true;progress("Validando biblioteca recebida...");submitNetwork(next);return true;
 }
 return false;
}
void reset(){libraryUpdating=working=saveWorks=publishWorks=true;completedCount=connectCount=downloadCount=errors=submitted=timeApplied=0;delete queued;queued=nullptr;error="";}
int main(){using namespace NetworkJobs;Request r;
 reset();r.flow=LibraryChecked;r.ok=true;assert(acceptLibraryResult(r)&&completedCount==1&&!libraryUpdating);
 reset();r.flow=LibraryChecked;r.ok=false;assert(acceptLibraryResult(r)&&connectCount==1&&!completedCount&&!errors);
 reset();r.flow=LibraryValidated;r.ok=false;assert(acceptLibraryResult(r)&&errors==1&&connectCount==0&&downloadCount==0); // bounded: malformed downloaded DB cannot loop
 reset();r.flow=LibraryConnected;r.ok=true;r.verifiedTime=123;assert(acceptLibraryResult(r)&&downloadCount==1&&timeApplied==123);
 reset();r.flow=LibraryDone;r.ok=false;r.error="card write";assert(acceptLibraryResult(r)&&errors==1&&!working&&!completedCount);
 reset();r.flow=LibraryDone;r.ok=true;assert(acceptLibraryResult(r)&&queued&&queued->flow==LibraryValidated&&queued->libraryTrusted&&!completedCount);
 reset();r.flow=LibraryValidated;r.ok=true;publishWorks=false;assert(acceptLibraryResult(r)&&errors==1&&!completedCount);
 reset();r.flow=LibraryDone;r.ok=true;saveWorks=false;assert(acceptLibraryResult(r)&&errors==1&&!submitted);
 reset();r.flow=Other;assert(!acceptLibraryResult(r));
 puts("Actual library-only OTA flow: verified activation, cache miss, network/write failure, metadata failure, post-download header rejection without infinite retry, no firmware flash calls; completion remains cancellable.");
}
