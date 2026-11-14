#pragma once
#include <stdint.h>
#include <string.h>
namespace RecoveryLayout {
struct Rect {int x,y,w,h;};
inline bool hit(Rect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
inline bool overlaps(Rect a,Rect b){return a.x<b.x+b.w&&b.x<a.x+a.w&&a.y<b.y+b.h&&b.y<a.y+a.h;}
constexpr unsigned Rows=4,Keys=36;
constexpr Rect Cancel{12,284,146,32},Connect{164,284,304,32},Show{372,74,96,34};
constexpr Rect Shift{12,215,62,29},Erase{405,215,63,29},Symbols{12,248,76,29},Space{94,248,235,29},Clear{335,248,133,29};
inline Rect key(unsigned n){unsigned row=n<10?0:n<20?1:n<29?2:3;unsigned start=row<2?row*10:row==2?20:29;int x=row<2?12:row==2?35:81;return {x+int(n-start)*46,116+int(row)*33,42,29};}
inline char character(unsigned mode,unsigned n){
 const char *digits="1234567890",*q=mode==0?"qwertyuiop":mode==1?"QWERTYUIOP":mode==2?"!@#$%^&*()":"\\|<>`~!?@#";
 const char *a=mode==0?"asdfghjkl":mode==1?"ASDFGHJKL":"-_=+[]{};";
 const char *z=mode==0?"zxcvbnm":mode==1?"ZXCVBNM":":,./?'\"";
 return n<10?digits[n]:n<20?q[n-10]:n<29?a[n-20]:n<36?z[n-29]:0;
}
enum Action {None=-1,Key=0,ToggleCase=100,Backspace,ToggleSymbols,InsertSpace,ClearInput,ToggleVisible,CancelInput,ConnectWifi};
inline int action(int x,int y){for(unsigned n=0;n<Keys;++n)if(hit(key(n),x,y))return n;if(hit(Shift,x,y))return ToggleCase;if(hit(Erase,x,y))return Backspace;if(hit(Symbols,x,y))return ToggleSymbols;if(hit(Space,x,y))return InsertSpace;if(hit(Clear,x,y))return ClearInput;if(hit(Show,x,y))return ToggleVisible;if(hit(Cancel,x,y))return CancelInput;if(hit(Connect,x,y))return ConnectWifi;return None;}
inline Rect row(unsigned i){return {12,80+int(i)*42,456,36};}
inline int rowAt(int x,int y){for(unsigned i=0;i<Rows;i++)if(hit(row(i),x,y))return i;return -1;}
constexpr Rect ProgressBack{12,46,112,20};
constexpr Rect ChangeNetwork{12,270,456,40};
constexpr Rect FooterLeft{12,270,220,40},FooterRight{244,270,224,40},ErrorNetwork{12,220,456,36};
struct TouchReader {
 uint8_t data[9]={};unsigned used=0;
 void reset(){used=0;}
 bool feed(uint8_t b,int&x,int&y,bool&down){if(!used){if(b!=0x67)return false;data[used++]=b;return false;}data[used++]=b;if(used<9)return false;used=0;if(data[6]!=255||data[7]!=255||data[8]!=255||data[5]>1)return false;x=(data[1]<<8)|data[2];y=(data[3]<<8)|data[4];down=data[5];return x<480&&y<320;}
};
}
