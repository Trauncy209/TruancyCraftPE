#pragma once
#include "NetherReferencePopulation.h"
// Unlike populate(), this operates on the LIVE finite world, after the bridge
// consumed the SAME population RNG. No scratch/delta merge, no chunk-order sort.
// World must implement tickSpring(Random*,x,y,z), canMushroomSurvive and normal
// get/set/heightmap methods. tickSpring includes setInstaTick and a FIFO tick.
namespace ReferenceNether {
template<class World> bool liveSpring(World* w,Random* r,int x,int y,int z) {
    if(w->getTile(x,y+1,z)!=87 || w->getTile(x,y-1,z)!=87) return false;
    if(w->getTile(x,y,z)!=0 && w->getTile(x,y,z)!=87) return false;
    int rocks=0,holes=0;
    const int dx[]={-1,1,0,0,0},dy[]={0,0,0,0,-1},dz[]={0,0,-1,1,0};
    for(int i=0;i<5;++i) {int t=w->getTile(x+dx[i],y+dy[i],z+dz[i]);if(t==87)++rocks;if(t==0)++holes;}
    if(rocks==4 && holes==1) {
        w->setTile(x,y,z,10);
        w->tickSpring(r,x,y,z);
    }
    return true;
}
template<class World,class Bridge> void postProcessFinite(World* w,Random* r,int64_t seed,int xt,int zt,Bridge bridge) {
    seedPopulation(*r,seed,xt-8,zt-8);
    bridge(r,xt,zt);
    const int xo=xt*16,zo=zt*16;
    for(int i=0;i<8;++i) {int x=xo+r->nextInt(16)+8,y=r->nextInt(120)+4,z=zo+r->nextInt(16)+8;liveSpring(w,r,x,y,z);}
    int count=r->nextInt(r->nextInt(10)+1)+1;
    for(int i=0;i<count;++i) {int x=xo+r->nextInt(16)+8,y=r->nextInt(120)+4,z=zo+r->nextInt(16)+8;fire(w,r,x,y,z);}
    count=r->nextInt(r->nextInt(10)+1);
    for(int i=0;i<count;++i) {int x=xo+r->nextInt(16)+8,y=r->nextInt(120)+4,z=zo+r->nextInt(16)+8;glow(w,r,x,y,z);}
    for(int i=0;i<10;++i) {int x=xo+r->nextInt(16)+8,y=r->nextInt(128),z=zo+r->nextInt(16)+8;glow(w,r,x,y,z);}
    for(int k=0;k<2;++k) if(r->nextInt(1)==0) {
        int x=xo+r->nextInt(16)+8,y=r->nextInt(128),z=zo+r->nextInt(16)+8;
        mushroom(w,r,x,y,z,39+k);
    }
    for(int i=0;i<16;++i) {int x=xo+r->nextInt(16),y=r->nextInt(108)+10,z=zo+r->nextInt(16);ore(w,r,x,y,z,153,13,87);}
}
}
