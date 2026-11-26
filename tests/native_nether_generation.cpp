#include "world/level/Level.h"
#include "world/level/LevelSettings.h"
#include "world/level/dimension/HellDimension.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/chunk/LevelChunk.h"
#include "world/level/levelgen/HellRandomLevelSource.h"
#include "world/level/material/Material.h"
#include "world/level/tile/Tile.h"
#include "world/level/biome/Biome.h"
#include "world/item/Item.h"
#include "util/Mth.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <new>
#include <stdint.h>
#include <vector>
#define REQUIRE(c) do { if(!(c)) { fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#c); std::exit(1); } } while(0)
static uint64_t hashBytes(uint64_t h,const unsigned char* b,size_t n) {
    for(size_t i=0;i<n;++i) { h^=b[i]; h*=UINT64_C(1099511628211); } return h;
}
struct NativeNetherGenerationProbe {
    static void seams(HellRandomLevelSource& gen) {
        for(auto p:std::vector<std::pair<int,int> >{{-1,0},{0,-1},{0,0},{7,8},{14,15}}) {
            float a[425],east[425],south[425];
            gen.getHeights(a,p.first*4,0,p.second*4,5,17,5);
            gen.getHeights(east,(p.first+1)*4,0,p.second*4,5,17,5);
            gen.getHeights(south,p.first*4,0,(p.second+1)*4,5,17,5);
            for(int t=0;t<5;++t) for(int y=0;y<17;++y) {
                REQUIRE(a[(4*5+t)*17+y]==east[t*17+y]);
                REQUIRE(a[(t*5+4)*17+y]==south[(t*5)*17+y]);
            }
        }
        printf("PASS exact shared density planes on both axes, including negative/boundary coordinates\n");
    }
};
int main(int argc,char**argv) {
    REQUIRE(argc==4);
    long seed=strtol(argv[1],NULL,10); int order=atoi(argv[2]),fill=atoi(argv[3]);
    Mth::initMth(); Material::initMaterials(); Tile::initTiles(); Biome::initBiomes(); Item::initItems();
    MemoryLevelStorage storage;
    // This regression fixes the historical generator; reference-v1 has its own
    // independent golden fixture and must not inherit the legacy wart assertion.
    LevelSettings settings(seed,GameType::Survival);settings.setNativeNetherGenerationVersion(0);
    Level level(&storage,"deterministic-nether",settings,LGV_ORIGINAL,new HellDimension());
    void* memory=::operator new(sizeof(HellRandomLevelSource));
    memset(memory,fill,sizeof(HellRandomLevelSource));
    HellRandomLevelSource* gen=new(memory) HellRandomLevelSource(&level,seed);
    int bad[][2]={{-1,0},{0,-1},{-16,-16},{16,0},{0,16},{16,16},{65536,0},{0,65536}};
    for(auto& p:bad) { REQUIRE(!gen->hasChunk(p[0],p[1])); REQUIRE(!gen->hasChunkNow(p[0],p[1])); REQUIRE(gen->getChunk(p[0],p[1])==NULL); }
    std::vector<std::pair<int,int> > positions;
    // Includes all four bounded corners, adjacent boundary chunks and seams in
    // both axes, not just a symmetric origin sample.
    for(int x:{0,1,7,8,14,15}) for(int z:{0,1,7,8,14,15}) positions.push_back({x,z});
    if(order==1) std::reverse(positions.begin(),positions.end());
    if(order==2) { Random r(941); for(size_t i=positions.size()-1;i>0;--i) std::swap(positions[i],positions[r.nextInt(i+1)]); }
    std::map<std::pair<int,int>,std::vector<unsigned char> > snapshots;
    std::vector<LevelChunk*> owned;
    uint64_t counts[256]={};
    for(auto p:positions) {
        LevelChunk* c=gen->getChunk(p.first,p.second); REQUIRE(c && c->isAt(p.first,p.second));
        REQUIRE(gen->getChunk(p.first,p.second)==c);
        REQUIRE(gen->hasChunkNow(p.first,p.second)); owned.push_back(c);
        unsigned char* b=c->getBlockData(); REQUIRE(b);
        snapshots[p]=std::vector<unsigned char>(b,b+LevelChunk::ChunkBlockCount);
        for(int x=0;x<16;++x) for(int z=0;z<16;++z) {
            REQUIRE(c->getTile(x,0,z)==Tile::unbreakable->id);
            REQUIRE(c->getTile(x,127,z)==Tile::unbreakable->id);
            for(int y=0;y<128;++y) {
                int t=c->getTile(x,y,z); REQUIRE(t==b[(x*16+z)*128+y]); ++counts[t];
                REQUIRE(t!=Tile::netherStalk->id); // wart is fortress-cultivated
                if(t==((Tile*)Tile::fire)->id) REQUIRE(c->getTile(x,y-1,z)==Tile::netherrack->id || c->getTile(x,y-1,z)==Tile::netherQuartz->id);
            }
        }
    }
    for(auto& p:bad) { REQUIRE(!gen->hasChunkNow(p[0],p[1])); REQUIRE(gen->getChunk(p[0],p[1])==NULL); }
    // Producing later chunks must never mutate a previously returned chunk.
    uint64_t hash=UINT64_C(14695981039346656037);
    for(auto& entry:snapshots) {
        auto p=entry.first; LevelChunk* c=gen->getChunk(p.first,p.second);
        REQUIRE(!memcmp(&entry.second[0],c->getBlockData(),entry.second.size()));
        hash=hashBytes(hash,c->getBlockData(),LevelChunk::ChunkBlockCount);
    }
    REQUIRE(counts[Tile::netherrack->id]>100000);
    REQUIRE(counts[0]>100000);
    REQUIRE(counts[Tile::calmLava->id]>100);
    REQUIRE(counts[Tile::hellSand->id]>100);
    REQUIRE(counts[Tile::netherQuartz->id]>100);
    REQUIRE(counts[((Tile*)Tile::fire)->id]>0);
    // Glowstone is rare; require it across a complete-world sample in fortress test.
    printf("HASH terrain seed=%ld %016llx\n",seed,(unsigned long long)hash);
    printf("PASS terrain chunks=%zu lava=%llu soul_sand=%llu quartz=%llu fire=%llu glowstone=%llu\n",positions.size(),(unsigned long long)counts[11],(unsigned long long)counts[88],(unsigned long long)counts[153],(unsigned long long)counts[51],(unsigned long long)counts[89]);
    NativeNetherGenerationProbe::seams(*gen);
    for(auto* c:owned) delete c;
    gen->~HellRandomLevelSource(); ::operator delete(memory);
}
