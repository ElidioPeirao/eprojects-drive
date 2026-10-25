#pragma once
#include <stdint.h>
typedef struct {unsigned x,y,w,h,tailX,tailY;} DecimalMark;
static DecimalMark decimalMarkGeometry(unsigned width,unsigned height){
 DecimalMark m;unsigned size=height/20;if(size<2)size=2;if(size>5)size=5;
 m.w=m.h=size;m.x=width>size?(width-size)/2:0;m.y=height*4/5;
 if(m.y+size*2>=height)m.y=height-size*2-1;
 m.tailX=m.x?m.x-1:0;m.tailY=m.y+size*2;return m;
}
