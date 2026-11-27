#include "world/level/Level.h"
#include "world/level/LevelSettings.h"
#include "world/level/dimension/HellDimension.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/chunk/ChunkCache.h"
#include "world/level/material/Material.h"
#include "world/level/tile/Tile.h"
#include "world/level/tile/entity/TileEntity.h"
#include "world/level/biome/Biome.h"
#include "world/item/Item.h"
#include "world/entity/MobCategory.h"
#include "util/Mth.h"
#include <cstdio>
#include <cstdlib>
#define REQUIRE(c) do { if(!(c)) { fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#c); std::exit(1); } } while(0)
int main(int argc,char** argv) {
    REQUIRE(argc==2);setbuf(stdout,NULL);
    const int version=atoi(argv[1])?LGV_INFINITE:LGV_ORIGINAL;
    const bool unlimited=version==LGV_INFINITE;
    Mth::initMth();Material::initMaterials();Tile::initTiles();Biome::initBiomes();Item::initItems();TileEntity::initTileEntities();MobCategory::initMobCategories();
    MemoryLevelStorage storage;
    Level level(&storage,"native-nether-world-mode",LevelSettings(123456789,GameType::Survival),version,new HellDimension());
    level.setUpdateLights(false);
    REQUIRE(level.getLevelData()->getGeneratorVersion()==version);
    ChunkCache* cache=dynamic_cast<ChunkCache*>(level.getChunkSource());REQUIRE(cache);
    int exterior[][2]={{-1,0},{0,-1},{-16,-16},{16,0},{0,16},{16,16},{65536,0},{0,65536}};
    for(auto& p:exterior) {
        REQUIRE(cache->fits(p[0],p[1])==unlimited);
        if(!unlimited) {
            REQUIRE(!cache->hasChunkNow(p[0],p[1]));
            LevelChunk* empty=cache->getChunk(p[0],p[1]);REQUIRE(empty);REQUIRE(!empty->isAt(p[0],p[1]));
        } else {
            LevelChunk* c=level.getChunk(p[0],p[1]);REQUIRE(c&&c->isAt(p[0],p[1]));
            REQUIRE(c->terrainPopulated&&cache->hasChunkNow(p[0],p[1]));
        }
    }
    int valid[][2]={{15,15},{0,15},{15,0},{0,0},{14,15},{15,14},{7,8}};
    for(auto& p:valid) {
        LevelChunk* c=level.getChunk(p[0],p[1]);REQUIRE(c && c->isAt(p[0],p[1]));
        REQUIRE(cache->hasChunkNow(p[0],p[1])&&c->terrainPopulated);
        REQUIRE(c->getTile(0,0,0)==Tile::unbreakable->id);
        REQUIRE(c->getTile(15,127,15)==Tile::unbreakable->id);
    }
    LevelChunk* origin=level.getChunk(0,0);LevelChunk* corner=level.getChunk(15,15);
    REQUIRE(origin!=corner && origin->isAt(0,0) && corner->isAt(15,15));
    for(auto& p:exterior) REQUIRE(cache->fits(p[0],p[1])==unlimited);
    REQUIRE(level.getChunk(0,0)==origin && level.getChunk(15,15)==corner);
    printf("PASS production Nether finite/Unlimited bounds, population, roof/floor, no alias version=%d\n",version);
}
