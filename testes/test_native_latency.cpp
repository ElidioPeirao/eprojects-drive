bool libraryOnly=false,libraryUpdating=false;
#include <string>
#include <vector>
#include <algorithm>
#include <cassert>
#include <stdio.h>
#include "../recovery/DriveRecovery/NativeState.h"
#include "../recovery/DriveRecovery/RecoveryLayout.h"
using std::min;
struct String:std::string{using std::string::string;using std::string::operator=;String(const std::string&s):std::string(s){}String(unsigned n):std::string(std::to_string(n)){}String(size_t n):std::string(std::to_string(n)){}String(int n):std::string(std::to_string(n)){}String substring(size_t a,size_t b=std::string::npos)const{return substr(a,b==std::string::npos?b:b-a);}};
String operator+(const String&a,int n){return std::string(a)+std::to_string(n);}String operator+(const String&a,unsigned n){return std::string(a)+std::to_string(n);}
int progressBackShown=-1;void progressBack(){}
std::vector<std::string>commands;void cmd(const String&s){commands.push_back(s);}String clean(String s){return s;}
enum Screen{Home,Networks,Keyboard,Versions,Summary,Progress,Error,Done};Screen screen=Home;
uint32_t ticks=1000,lastProgress=0;uint32_t millis(){return ticks;}unsigned BORDER=100,ORANGE=64448;String progressMessage,input,chosenSsid,homeStatus;int pressedKey=-1,keyPage=0,listOffset=0,networks=0,releaseCount=0;bool passwordVisible=false,scanRequested=false;
struct Entry{String ssid,tag;int rssi=0;};Entry cachedWifi[32],releases[10];
struct Prefs{String getString(const char*,const char*){return "test";}unsigned getUChar(const char*,unsigned){return 0;}}settings;
struct{String version="3.1.7";}job;struct{bool firmware=true,hmi=false,maintenance=false;}plan;struct{unsigned total=0;}timing;
String userMessage(String m){return m;}String durationText(unsigned){return "1 min";}
namespace SdExperience{bool same(const char*,const char*){return false;}}
namespace SdPolicy{enum Phase{Idle};bool canExit(Phase){return true;}}
#include "../recovery/DriveRecovery/NativeUi.h"
unsigned pages(){return std::count_if(commands.begin(),commands.end(),[](const auto&s){return s.rfind("page ",0)==0;});}
bool contains(const char*s){return std::find(commands.begin(),commands.end(),s)!=commands.end();}
int main(){
 nProgress("Conectando",0,0);assert(pages()==1);commands.clear();nProgress("Preparando conexao",0,0);unsigned partial=commands.size();assert(pages()==0&&contains("tMsg.txt=\"Preparando conexao\""));
 nativeCache.invalidate();commands.clear();nProgress("Buscando versoes",0,0);unsigned reload=commands.size();assert(pages()==1&&partial<reload);
 commands.clear();nProgress("Buscando versoes",0,0);assert(commands.empty());
 networks=4;for(int i=0;i<4;i++){cachedWifi[i].ssid="Test"+std::to_string(i);cachedWifi[i].rssi=-50;}commands.clear();nNetworks();assert(pages()==1);commands.clear();nNetworks();assert(pages()==0&&commands.size()<=1);
 networks=1;commands.clear();nNetworks();assert(pages()==0&&contains("tRow1.txt=\"\"")&&contains("tRow3.txt=\"\""));
 networks=0;scanRequested=true;commands.clear();nNetworks();assert(contains("vis tEmpty,1"));networks=1;commands.clear();nNetworks();assert(contains("vis tEmpty,0"));
 commands.clear();nKeyboard();assert(pages()==1);commands.clear();nKeyboard();assert(commands.empty());
 auto before=nativeCache;assert(!nativeCache.text("tCount","0/63"));std::string longValue(120,'x');assert(nativeCache.text("tLong",longValue.c_str()));assert(nativeCache.text("tLong",longValue.c_str()));
 commands.clear();nHome();assert(pages()==1);commands.clear();nKeyboard();assert(pages()==1);nativeCache.invalidate();commands.clear();nKeyboard();assert(pages()==1);
 homeStatus="Nenhuma atualizacao disponivel.";commands.clear();nHome();assert(contains("tMsg.txt=\"Nenhuma atualizacao disponivel.\""));printf("Actual native UI: message updates %u commands vs %u on full reload; no page reload on same page; unchanged fields suppressed; list shrink/empty-state and keyboard navigation passed. Cache RAM=%zu bytes.\n",partial,reload,sizeof(NativeState::Cache));
}
