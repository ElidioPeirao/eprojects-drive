#include <fstream>
#include <iterator>
#include <filesystem>
#include <algorithm>
#include "dtc_mock_sdk/dtc_mock.h"
#include "../firmware/NextionBluetooth/DtcLibrary.cpp"
using std::max;
constexpr unsigned UI_BG=2113,UI_CARD=4226,UI_LINE=8452;
int activePage=20;bool dirty=false;
struct Session{unsigned token=1;}uiSession;
bool enabled=true;bool uiAction(Session*,unsigned){return enabled;}
String driveShown[8];const char*UI_PAGES[48]={};
std::vector<String>commands;
unsigned themeAccent(){return 64512;}unsigned themeIndex(){return 1;}
String safeText(const String&s,unsigned n){return s.substr(0,n);}
void command(const String&s){commands.push_back(s);}
void picture(int x,int y,int id){assert(x>=0&&x<480&&y>=0&&y<320&&id>0);}
namespace DtcLibraryUi{void cancel();}
void navigate(const char*,int page){DtcLibraryUi::cancel();activePage=page;}
void dtcFormat(uint16_t code,char*out){snprintf(out,6,"%c%04X","PCBU"[code>>14],code&16383);}
#include "../firmware/NextionBluetooth/DtcBuiltin.h"
#include "../firmware/NextionBluetooth/DtcLibraryUi.h"
void work(){workerContext=true;for(unsigned i=0;i<12;i++)DtcLibrary::work();workerContext=false;}
void render(){commands.clear();DtcLibraryUi::render();for(auto&s:commands){int x,y,w,h;if(sscanf(s.c_str(),"fill %d,%d,%d,%d",&x,&y,&w,&h)==4||sscanf(s.c_str(),"xstr %d,%d,%d,%d",&x,&y,&w,&h)==4)assert(x>=0&&y>=0&&w>0&&h>0&&x+w<=480&&y+h<=320);assert(s.find(".x=")==s.npos&&s.find(".w=")==s.npos&&s.find(".h=")==s.npos);}}
void key(unsigned value){DtcLibraryUi::tap(30+(value%4)*116,125+(value/4)*31);}
int main(){
 std::ifstream f(std::filesystem::path(__FILE__).parent_path().parent_path()/"cartao/drive-dtc/library.bin",std::ios::binary);disk["/drive-dtc/library.bin"].assign(std::istreambuf_iterator<char>(f),{});DtcLibrary::begin();
 assert(!DtcLibraryUi::shortcut(200,260));enabled=false;assert(!DtcLibraryUi::shortcut(270,290));enabled=true;
 assert(DtcLibraryUi::shortcut(270,290)&&DtcLibraryUi::opened());render();assert(ioCalls==0);work();render();auto reads=ioCalls;DtcLibraryUi::render();assert(reads==ioCalls);
 DtcLibraryUi::tap(350,180);assert(DtcLibraryUi::mode==DtcLibraryUi::Input);render();key(15);assert(DtcLibraryUi::inputUsed==0);DtcLibraryUi::tap(122,125);assert(DtcLibraryUi::inputUsed==0); // gap
 key(0);key(1);key(7);key(1);key(2);assert(DtcLibraryUi::inputUsed==4);DtcLibraryUi::tap(380,290);assert(DtcLibraryUi::mode==DtcLibraryUi::Entry&&DtcLibraryUi::entryCode==0x171);render();work();render();DtcDb::Result out;assert(DtcLibrary::lookup(0x171,false,out)&&out.portuguese);
 DtcLibraryUi::tap(170,290);assert(DtcLibraryUi::english);render();work();render();DtcLibraryUi::tap(300,290);render();DtcLibraryUi::tap(400,290);assert(DtcLibraryUi::mode==DtcLibraryUi::Brands);render();DtcLibraryUi::tap(5,90);assert(DtcLibraryUi::mode==DtcLibraryUi::Brands);DtcLibraryUi::tap(40,90);assert(DtcLibraryUi::mode==DtcLibraryUi::Entry);render();
 char lines[12][53]={};String text(320,'A');assert(DtcLibraryUi::wrapped(text.c_str(),lines)==7);for(unsigned i=0;i<6;i++)assert(strlen(lines[i])==52);assert(strlen(lines[6])==8);
 DtcLibraryUi::tap(40,290);assert(DtcLibraryUi::mode==DtcLibraryUi::Home);DtcLibraryUi::tap(50,180);for(unsigned i=0;i<13;i++){render();DtcLibraryUi::tap(350,290);}assert(DtcLibraryUi::brandPage==0);
 DtcLibraryUi::tap(50,290);DtcLibraryUi::tap(50,290);assert(!DtcLibraryUi::opened()&&activePage==20);
 activePage=14;DtcLibraryUi::openEntry(0x300);render();work();render();DtcLibraryUi::tap(40,290);assert(!DtcLibraryUi::opened()&&activePage==14);
 activePage=20;DtcLibrary::retry();cardPresent=false;DtcLibraryUi::open();work();render();assert(DtcLibrary::state()==DtcLibrary::NoCard);assert(String(DtcLibraryUi::stateLabel()).find("cartao")!=String::npos);
 DtcLibraryUi::openEntry(0x300);render();bool fallback=false,explanation=false;for(auto&cmd:commands){fallback|=cmd.find("Falhas de combustao")!=String::npos;explanation|=cmd.find("Base interna / PT")!=String::npos;}assert(fallback&&explanation);DtcLibraryUi::tap(170,290);render();explanation=false;for(auto&cmd:commands)explanation|=cmd.find("Base interna / PT")!=String::npos;assert(explanation); // no false English label for Portuguese fallback
 DtcLibraryUi::openEntry(0x1fff);render();fallback=false;for(auto&cmd:commands)fallback|=cmd.find("Base interna / PT")!=String::npos;assert(!fallback); // never invent OEM definitions
 cardPresent=true;DtcLibraryUi::tap(280,290);render();work();render();assert(DtcLibrary::state()==DtcLibrary::Ready); // retry directly from entry
 DtcLibraryUi::cancel();DtcLibraryUi::systemButton();assert(driveShown[6]=="DTCDB");assert(DtcLibraryUi::shortcut(200,290)&&activePage==10);
 puts("Actual library UI: offline system shortcut, gated touch, manual lookup, hex validation, gap hitboxes, PT/EN, bounded complete text wrapping, all brand pages, return paths, missing card, all geometry within 480x320; no unsupported native resizing; real internal descriptions remain available with truthful PT source when SD is unavailable; unknown codes are not invented; entry retry recovers.");
}
