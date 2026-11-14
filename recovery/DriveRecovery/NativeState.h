#pragma once
#include <stdint.h>
#include <string.h>
namespace NativeState {
// Exact comparisons, fixed RAM, and page-scoped invalidation; no hash collisions.
struct Cache {
 char page[24]={};
 struct Text{char name[16],value[80];};Text texts[12]={};unsigned textCount=0;
 struct Picture{char name[16];uint16_t value;};Picture pictures[48]={};unsigned pictureCount=0;
 struct Visible{char name[16];bool value;};Visible visible[12]={};unsigned visibleCount=0;
 void invalidate(){page[0]=0;textCount=pictureCount=visibleCount=0;}
 bool enter(const char*name){if(!strcmp(page,name))return false;invalidate();if(strlen(name)<sizeof(page))strcpy(page,name);return true;}
 bool text(const char*name,const char*value){if(strlen(name)>=16||strlen(value)>=80)return true;for(unsigned i=0;i<textCount;i++)if(!strcmp(texts[i].name,name)){if(!strcmp(texts[i].value,value))return false;strcpy(texts[i].value,value);return true;}if(textCount<12){strcpy(texts[textCount].name,name);strcpy(texts[textCount++].value,value);}return true;}
 bool picture(const char*name,uint16_t value){if(strlen(name)>=16)return true;for(unsigned i=0;i<pictureCount;i++)if(!strcmp(pictures[i].name,name)){if(pictures[i].value==value)return false;pictures[i].value=value;return true;}if(pictureCount<48){strcpy(pictures[pictureCount].name,name);pictures[pictureCount++].value=value;}return true;}
 bool visibility(const char*name,bool value){if(strlen(name)>=16)return true;for(unsigned i=0;i<visibleCount;i++)if(!strcmp(visible[i].name,name)){if(visible[i].value==value)return false;visible[i].value=value;return true;}if(visibleCount<12){strcpy(visible[visibleCount].name,name);visible[visibleCount++].value=value;}return true;}
};
}
