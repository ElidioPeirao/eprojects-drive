#include "../recovery/DriveRecovery/RecoveryLayout.h"
#include <cassert>
#include <cstdio>
#include <vector>
int main(){using namespace RecoveryLayout;std::vector<Rect> boxes;for(unsigned i=0;i<Keys;++i)boxes.push_back(key(i));for(auto r:{Shift,Erase,Symbols,Space,Clear,Show,Cancel,Connect})boxes.push_back(r);
 for(unsigned i=0;i<boxes.size();++i){auto a=boxes[i];assert(a.x>=0&&a.y>=0&&a.x+a.w<=480&&a.y+a.h<=320&&a.h>=29);for(unsigned j=i+1;j<boxes.size();++j)assert(!overlaps(a,boxes[j]));}
 for(unsigned i=0;i<Keys;++i){auto r=key(i);assert(action(r.x+r.w/2,r.y+r.h/2)==int(i));}
 for(unsigned row=0;row<Rows;row++){auto r=RecoveryLayout::row(row);assert(rowAt(r.x+1,r.y+1)==int(row));assert(rowAt(r.x+1,r.y+r.h)==-1);}
 assert(action(0,0)==None&&action(479,319)==None&&action(55,120)==None);assert(action(420,90)==ToggleVisible&&action(300,299)==ConnectWifi&&action(40,299)==CancelInput);
 bool reachable[127]={};reachable[32]=true;for(unsigned mode=0;mode<4;mode++)for(unsigned n=0;n<Keys;n++){unsigned char c=character(mode,n);assert(c>=33&&c<=126);reachable[c]=true;}for(unsigned c=32;c<=126;c++)assert(reachable[c]);assert(character(0,10)=='q'&&character(1,10)=='Q');
 TouchReader decoder;int x=0,y=0;bool down=true;uint8_t packet[]={0x67,1,44,1,32,0,255,255,255};for(unsigned i=0;i<8;i++)assert(!decoder.feed(packet[i],x,y,down));assert(decoder.feed(packet[8],x,y,down)&&!down&&x==300&&y==288&&hit(ChangeNetwork,x,y));
 packet[5]=1;bool ok=false;for(auto b:packet)ok=decoder.feed(b,x,y,down)||ok;assert(ok&&down);packet[6]=0;ok=false;for(auto b:packet)ok=decoder.feed(b,x,y,down)||ok;assert(!ok);
 assert(!hit(FooterRight,240,290)&&!hit(FooterLeft,235,290)&&!hit(ChangeNetwork,20,319));
 puts("Recovery layout: 44 touch targets, QWERTY, all printable characters, gaps, bounds and cancel packets passed");
}
