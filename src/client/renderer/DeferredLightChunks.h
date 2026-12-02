#ifndef TCPE_DEFERRED_LIGHT_CHUNKS_H
#define TCPE_DEFERRED_LIGHT_CHUNKS_H
#include <mutex>
#include <set>
#include <tuple>
// Pure-light callbacks must never mutate render chunks re-entrantly. Coalesce
// voxel updates into bounded section coordinates; drain only before rebuilding.
class DeferredLightChunks {
public:
 using Key=std::tuple<int,int,int>;
 struct Batch { bool all=false; std::set<Key> sections; };
 void record(int x,int y,int z){
  std::lock_guard<std::mutex> guard(mutex);
  if(pending.all)return;
  for(int cx=section(x-1);cx<=section(x+1);++cx)
   for(int cy=section(y-1);cy<=section(y+1);++cy)
    for(int cz=section(z-1);cz<=section(z+1);++cz){
     if(cy<0||cy>=8)continue;
     pending.sections.emplace(cx,cy,cz);
     if(pending.sections.size()>4096){pending.sections.clear();pending.all=true;return;}
    }
 }
 Batch take(){std::lock_guard<std::mutex> guard(mutex);Batch batch;batch.all=pending.all;batch.sections.swap(pending.sections);pending.all=false;return batch;}
 void clear(){std::lock_guard<std::mutex> guard(mutex);pending.sections.clear();pending.all=false;}
private:
 static int section(int v){return v>=0?v/16:(v-15)/16;}
 std::mutex mutex;
 Batch pending;
};
#endif
