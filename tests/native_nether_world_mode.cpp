#include "world/level/Level.h"
#include "world/level/LevelSettings.h"
#include "world/level/dimension/HellDimension.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/chunk/ChunkCache.h"
#include "world/level/portal/PortalForcer.h"
#include "world/level/material/Material.h"
#include "world/level/tile/Tile.h"
#include "world/level/tile/entity/TileEntity.h"
#include "world/level/biome/Biome.h"
#include "world/item/Item.h"
#include "world/entity/MobCategory.h"
#include "util/Mth.h"
#include <cstdio>
#include <cstdlib>
#define REQUIRE(c) do {if(!(c)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#c);exit(1);}}while(0)
int main(int argc,char**argv){
 setbuf(stdout,NULL); Mth::initMth();Material::initMaterials();Tile::initTiles();Biome::initBiomes();Item::initItems();TileEntity::initTileEntities();MobCategory::initMobCategories();
 MemoryLevelStorage storage; LevelSettings settings(123456789,GameType::Survival);
 Level finite(&storage,"finite",settings,LGV_ORIGINAL,new HellDimension());
 auto* fc=dynamic_cast<ChunkCache*>(finite.getChunkSource());REQUIRE(fc);REQUIRE(!fc->fits(-1,0));REQUIRE(!fc->fits(16,0));REQUIRE(PortalForcer::clamp(&finite,-100)==5);
 MemoryLevelStorage storage2; Level unlimited(&storage2,"unlimited",settings,LGV_INFINITE,new HellDimension());
 auto* cache=dynamic_cast<ChunkCache*>(unlimited.getChunkSource());REQUIRE(cache);REQUIRE(cache->fits(-1,0));REQUIRE(cache->fits(16,0));REQUIRE(cache->fits(65536,0));REQUIRE(PortalForcer::clamp(&unlimited,-100)==-100);
 REQUIRE(!cache->fits(Level::MAX_LEVEL_SIZE/16,0));REQUIRE(!cache->fits(-Level::MAX_LEVEL_SIZE/16-1,0));
 REQUIRE(!cache->getChunk(Level::MAX_LEVEL_SIZE/16,0)->isAt(Level::MAX_LEVEL_SIZE/16,0));
 int points[][2]={{-20,-17},{35,41},{65536,0},{0,0}};
 for(auto& p:points){auto* c=unlimited.getChunk(p[0],p[1]);REQUIRE(c&&c->isAt(p[0],p[1]));REQUIRE(c->terrainPopulated);REQUIRE(c->getTile(0,0,0)==7);REQUIRE(c->getTile(15,127,15)==7);REQUIRE(cache->hasChunkNow(p[0],p[1]));printf("generated %d,%d\n",p[0],p[1]);}
 auto* a=unlimited.getChunk(0,0);auto* b=unlimited.getChunk(65536,0);REQUIRE(a!=b);REQUIRE(a->isAt(0,0)&&b->isAt(65536,0));
 // At an old finite edge the unlimited mode must not stamp side walls.
 auto* edge=unlimited.getChunk(0,7);int open=0;for(int y=10;y<110;++y)for(int z=0;z<16;++z)if(edge->getTile(0,y,z)!=7)++open;REQUIRE(open>100);
 printf("PASS native finite/Unlimited Nether mode, negative/distant chunks, no alias or finite walls\n");
}
