#include <cstdio>
#include <vector>
#include <string>
#include <fstream>
#include <iterator>
#include <filesystem>
#include <cassert>
#include <cstring>
#include "../firmware/NextionBluetooth/DtcDatabase.h"
#include "../firmware/NextionBluetooth/DtcCatalog.h"
using namespace DtcDb;
struct Bytes:Access{std::vector<uint8_t> data;unsigned calls=0,total=0;bool fail=false;uint32_t size()override{return data.size();}bool read(uint32_t at,void*p,size_t n)override{calls++;total+=n;if(fail||at>data.size()||n>data.size()-at)return false;memcpy(p,data.data()+at,n);return true;}};
uint16_t code(const char*s){unsigned x=0;sscanf(s+1,"%x",&x);return (strchr("PCBU",s[0])-"PCBU")<<14|x;}
void put32(uint8_t*p,uint32_t x){for(unsigned i=0;i<4;i++)p[i]=x>>(i*8);}
int main(){
 auto root=std::filesystem::path(__FILE__).parent_path().parent_path();std::ifstream f(root/"cartao/drive-dtc/library.bin",std::ios::binary);Bytes io;io.data.assign(std::istreambuf_iterator<char>(f),{});assert(!io.data.empty());auto original=io.data;Database db(io);assert(db.open(DtcCatalog::Signature)&&db.rows()>20000&&db.scopeCount()==DtcCatalog::ScopeCount);uint32_t count=db.rows();unsigned maxBytes=0;
 for(unsigned i=0;i<count;i++){
  auto*e=original.data()+HeaderSize+i*IndexSize;uint16_t c=u16(e),scope=u16(e+2);auto*p=original.data()+u32(e+4);auto en=u16(p+6),pt=u16(p+8);Result r;io.calls=io.total=0;assert(db.lookup(c,scope,false,r)==Found&&r.scope==scope&&r.source==e[11]);assert(std::string(r.text)==std::string((char*)p+10+(pt?en:0),pt?pt:en));maxBytes=io.total>maxBytes?io.total:maxBytes;assert(db.lookup(c,scope,true,r)==Found&&!r.portuguese&&std::string(r.text)==std::string((char*)p+10,en));
 }
 assert(maxBytes<2048&&sizeof(Database)<1024);Result r;assert(db.lookup(0,0,false,r)==NotFound);assert(db.lookup(code("P1000"),0,false,r)==NotFound);unsigned ford=0,hyundai=0;for(unsigned i=1;i<DtcCatalog::ScopeCount;i++){if(!strcmp(DtcCatalog::Scopes[i],"FORD"))ford=i;if(!strcmp(DtcCatalog::Scopes[i],"HYUNDAI"))hyundai=i;}assert(ford&&hyundai);assert(db.lookup(code("P1000"),ford,false,r)==Found&&r.scope==ford);assert(db.lookup(code("P1115"),hyundai,false,r)==Found&&r.scope==hyundai);assert(db.lookup(code("P0171"),ford,false,r)==Found&&r.scope==0&&r.portuguese);
 assert(db.lookup(code("P0310"),0,false,r)==Found&&strstr(r.text,"cilindro 10"));assert(db.lookup(code("P020A"),0,false,r)==Found&&!r.portuguese);assert(db.lookup(code("P0141"),0,false,r)==Found&&strstr(r.text,"sensor 2"));
 for(unsigned byte:{0u,8u,12u,16u,24u,28u,32u,76u}){io.data=original;io.data[byte]^=1;assert(!db.open(DtcCatalog::Signature));}
 io.data=original;assert(!db.open(DtcCatalog::Signature^1));assert(db.open(DtcCatalog::Signature));
 auto*e=io.data.data()+HeaderSize;auto at=u32(e+4);io.data[at+10]^=1;assert(db.lookup(u16(e),0,false,r)==Corrupt);io.data=original;assert(db.open(DtcCatalog::Signature));e=io.data.data()+HeaderSize;put32(e+4,1);assert(db.lookup(u16(e),0,false,r)==Corrupt);
 io.data=original;assert(db.open(DtcCatalog::Signature));e=io.data.data()+HeaderSize;at=u32(e+4);io.data[at+10]=0;put32(e+12,crc32(io.data.data()+at,u16(e+8)));assert(db.lookup(u16(e),0,false,r)==Corrupt);
 io.data=original;assert(db.open(DtcCatalog::Signature));io.fail=true;assert(db.lookup(code("P0171"),ford,false,r)==IoError);io.fail=false;io.data.resize(50);assert(!db.open(DtcCatalog::Signature));
 printf("Production binary reader: %u definitions PT/EN round-tripped, specific context isolation, generic precedence, correct decimal cylinder codes, bounded lookup (%u bytes), metadata/index/payload corruption and IO faults rejected. Reader object=%zu bytes.\n",count,maxBytes,sizeof(Database));
}
