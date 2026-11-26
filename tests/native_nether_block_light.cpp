#include "world/level/Level.h"
#include "world/level/LightLayer.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/chunk/ChunkCache.h"
#include "world/level/material/Material.h"
#include "world/level/tile/Tile.h"
#include "world/level/tile/entity/TileEntity.h"
#include "world/level/biome/Biome.h"
#include "world/entity/MobCategory.h"
#include "world/item/Item.h"
#include <cassert>
#include <cstdio>
#include <cstring>
// Controlled BLOCK fixture only: light values are always computed by the actual
// native ChunkCache/LevelChunk/LightUpdate engine, never supplied by this source.
struct AirSource:ChunkSource {
 Level* level;AirSource(Level* l):level(l){}
 bool hasChunk(int x,int z)override{return x>=0&&z>=0&&x<16&&z<16;}
 LevelChunk* getChunk(int x,int z)override {
  auto* blocks=new unsigned char[16*16*128];std::memset(blocks,0,16*16*128);
  if(x==3&&z==4)blocks[(15<<11)|(0<<7)|70]=89;
  auto* chunk=new LevelChunk(level,blocks,x,z);chunk->recalcHeightmap();return chunk;
 }
 LevelChunk* create(int x,int z)override{return getChunk(x,z);}
 void postProcess(ChunkSource*,int,int)override{}
 bool tick()override{return false;}bool shouldSave()override{return false;}
 Biome::MobList getMobsAt(const MobCategory&,int,int,int)override{return Biome::MobList();}
 std::string gatherStats()override{return "controlled air block fixture";}
};
struct LightLevel:Level {
 LightLevel():Level(new MemoryLevelStorage(),"native-light",LevelSettings(9,GameType::Survival,LGV_ORIGINAL),LGV_ORIGINAL,Dimension::getNew(-1)) {
  while(updateLights()){}delete _chunkSource;_chunkSource=new ChunkCache(this,getLevelStorage()->createChunkStorage(dimension),new AirSource(this));setUpdateLights(true);
 }
};
static void flush(Level* l){unsigned n=0;while(l->updateLights()){assert(++n<20000);}assert(l->getLightsToUpdate()==0);}
int main(){
 Mth::initMth();Material::initMaterials();MobCategory::initMobCategories();Tile::initTiles();Item::initItems();Biome::initBiomes();TileEntity::initTileEntities();
 auto* l=new LightLevel();l->getChunkAt(63,64);
 // The real light engine intentionally requires a loaded chunk halo.
 // Supply actual resident chunks; never replace its brightness reads.
 for(int cx=2;cx<=5;++cx)for(int cz=2;cz<=5;++cz)l->getChunk(cx,cz);
 flush(l);
 assert(l->getBrightness(LightLayer::Block,63,70,64)==15);
 assert(l->getBrightness(LightLayer::Block,64,70,64)==14);
 assert(l->getBrightness(LightLayer::Block,65,70,64)==13);
 l->setTileAndData(64,70,64,1,0);flush(l);assert(l->getBrightness(LightLayer::Block,64,70,64)==0);
 l->setTileAndData(64,70,64,0,0);flush(l);assert(l->getBrightness(LightLayer::Block,64,70,64)==14);
 l->setTileAndData(63,70,64,0,0);flush(l);assert(l->getBrightness(LightLayer::Block,64,70,64)==0);
 std::puts("PASS actual native Nether emitter initialization, cross-chunk attenuation, opacity changes and removal darkening");
}
