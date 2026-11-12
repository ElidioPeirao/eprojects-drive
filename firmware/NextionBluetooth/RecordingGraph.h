#pragma once
#include "RecordingStore.h"
namespace DriveRec {
static constexpr unsigned GRAPH_BINS=48;
struct GraphBin{int32_t low=0,high=0,first=0,last=0;uint16_t count=0,firstTime100=0,lastTime100=0;bool gap=false,firstValid=false,lastValid=false;};
struct Graph{uint32_t id=0,revision=0,duration=0;unsigned channel=0,validCount=0;bool ready=false,ok=false;Header header;int32_t low=0,high=0,mean=0;GraphBin bins[GRAPH_BINS];};
template<class Fs>void buildGraph(Store<Fs>&store,uint32_t id,unsigned channel,Graph&out){
 out={};out.id=id;out.channel=channel;out.ready=true;const auto*s=store.find(id);if(!s||s->active||channel>=s->header.count||!s->samples)return;
 out.header=s->header;out.duration=s->duration;Record r;int64_t sum=0;
 for(unsigned index=0;index<s->samples;index++){
  if(!store.record(id,index,r))return;
  unsigned bin=out.duration?(uint64_t)r.elapsed100*100*(GRAPH_BINS-1)/out.duration:0;if(bin>=GRAPH_BINS)bin=GRAPH_BINS-1;
  auto&b=out.bins[bin];bool valid=!!(r.valid&(1U<<channel));if(!b.count&&!b.gap)b.firstValid=valid;b.lastValid=valid;
  if(!valid){b.gap=true;continue;}
  int32_t v=r.values[channel];if(!b.count){b.low=b.high=b.first=v;b.firstTime100=r.elapsed100;}else{if(v<b.low)b.low=v;if(v>b.high)b.high=v;}b.last=v;b.lastTime100=r.elapsed100;b.count++;
  if(!out.validCount)out.low=out.high=v;else{if(v<out.low)out.low=v;if(v>out.high)out.high=v;}sum+=v;out.validCount++;
 }
 if(out.validCount)out.mean=(int32_t)(sum/(int64_t)out.validCount);out.ok=true;
}
template<class Fs>bool nearestRecord(Store<Fs>&store,uint32_t id,uint32_t timeMs,unsigned&index,Record&record){
 const auto*s=store.find(id);if(!s||s->active||!s->samples)return false;unsigned left=0,right=s->samples-1;Record found;
 while(left<right){unsigned mid=(left+right)/2;if(!store.record(id,mid,found))return false;if((uint32_t)found.elapsed100*100<timeMs)left=mid+1;else right=mid;}
 index=left;if(!store.record(id,index,record))return false;
 if(index){Record previous;if(!store.record(id,index-1,previous))return false;int64_t a=(int64_t)record.elapsed100*100-timeMs,b=(int64_t)timeMs-(int64_t)previous.elapsed100*100;if(a<0)a=-a;if(b<0)b=-b;if(b<=a){--index;record=previous;}}
 return true;
}
struct GraphRange{int64_t low=0,high=1;};
inline GraphRange graphRange(int32_t low,int32_t high){int64_t span=(int64_t)high-low,pad=span?span/12:((int64_t)low<0?-(int64_t)low:(int64_t)low)/20;if(pad<1)pad=1;return {(int64_t)low-pad,(int64_t)high+pad};}
inline unsigned graphY(int32_t value,GraphRange r){int64_t y=232-((int64_t)value-r.low)*78/(r.high-r.low);return y<154?154:y>232?232:(unsigned)y;}
}
