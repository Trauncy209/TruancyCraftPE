#include "client/renderer/DeferredLightChunks.h"
#include <cassert>
#include <cstdio>
#include <thread>
#include <vector>
int main(){
 DeferredLightChunks q;q.record(16,16,16);q.record(16,16,16);auto b=q.take();assert(!b.all&&b.sections.size()==8);assert(q.take().sections.empty());
 q.record(-16,16,-16);b=q.take();assert(b.sections.count({-2,0,-2})&&b.sections.count({-1,1,-1}));
 q.record(0,0,0);b=q.take();for(auto& p:b.sections)assert(std::get<1>(p)==0);
 // A drained snapshot is independent: callbacks during rebuild go next frame.
 q.record(10,10,10);b=q.take();q.record(80,80,80);assert(b.sections.count({0,0,0}));auto next=q.take();assert(!next.sections.count({0,0,0}));
 std::vector<std::thread> workers;for(int t=0;t<4;++t)workers.emplace_back([&q,t]{for(int i=0;i<1000;++i)q.record(t*64,64,64);});for(auto& t:workers)t.join();b=q.take();assert(!b.all&&b.sections.size()<=32);
 for(int i=0;i<5000;++i)q.record(i*64,64,64);b=q.take();assert(b.all&&b.sections.empty());assert(!q.take().all);
 q.record(0,16,0);q.clear();assert(q.take().sections.empty());
 puts("PASS deferred light queue: coalescing, negative seams, height bounds, reentrant snapshot isolation, concurrent producers, bounded overflow and dimension reset");
}
