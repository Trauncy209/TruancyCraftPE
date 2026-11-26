// Production integration test; run only with fresh coordinator-owned objects.
#include "world/level/Level.h"
#include "world/level/LevelSettings.h"
#include "world/level/dimension/HellDimension.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/levelgen/NetherBridgeFeature.h"
#include "world/level/levelgen/NetherBridgePieces.h"
#include "world/level/MobSpawner.h"
#include "world/level/material/Material.h"
#include "world/level/tile/Tile.h"
#include "world/level/tile/entity/TileEntity.h"
#include "world/level/biome/Biome.h"
#include "world/entity/player/Player.h"
#include "world/entity/MobCategory.h"
#include "world/entity/EntityTypes.h"
#include "world/item/Item.h"
#include "util/Mth.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
#define REQUIRE(c) do { if(!(c)) {fprintf(stderr,"FAIL %s:%d %s\n",__FILE__,__LINE__,#c);exit(1);} } while(0)
struct InspectFinishBridge:NetherBridgeFeature {
 StructureStart* start() {REQUIRE(cachedStructures.size()==1);return cachedStructures.begin()->second;}
};
static void clearEnemies(Level& level) {
 std::vector<Entity*> copy=level.entities;
 for(Entity* e:copy) if(e && !e->isPlayer()) {level.detachEntityForTransfer(e);delete e;}
}
int main() {
 Mth::initMth();Material::initMaterials();Tile::initTiles();Biome::initBiomes();Item::initItems();TileEntity::initTileEntities();MobCategory::initMobCategories();
 MemoryLevelStorage storage;
 LevelSettings legacySettings(12345,GameType::Survival);
 legacySettings.setNativeNetherGenerationVersion(0);
 Level level(&storage,"fortress-finish-disposable",legacySettings,LGV_ORIGINAL,new HellDimension());
 for(int x=0;x<16;++x) for(int z=0;z<16;++z) REQUIRE(level.getChunk(x,z));
 // F15: a strict StartPiece stamps the crossing without the custom loot chest.
 Random legacyRandom(77); ReferenceNether::Random ref(77);
 {
  NetherBridgeRandomScope scope(&ref);
  NetherBridgePieces::StartPiece strict(&legacyRandom,32,32,&level);
  BoundingBox clip(0,0,255,255);
  REQUIRE(strict.postProcess(&level,&legacyRandom,&clip));
  int x=strict.getWorldX(8,8),y=strict.getWorldY(5),z=strict.getWorldZ(8,8);
  REQUIRE(level.getTile(x,y,z)!=Tile::chest->id);
 }
 REQUIRE(NetherBridgeRandomScope::active==NULL);
 // Legacy policy still creates its historical custom chest.
 {
  NetherBridgePieces::StartPiece old(&legacyRandom,32,32,&level);
  BoundingBox clip(0,0,255,255);
  REQUIRE(old.postProcess(&level,&legacyRandom,&clip));
  REQUIRE(level.getTile(old.getWorldX(8,8),old.getWorldY(5),old.getWorldZ(8,8))==Tile::chest->id);
 }
 // F04: lookup must use real location-specific source data, not hardcoded 151.
 InspectFinishBridge bridge;bridge.apply(NULL,&level,0,0,NULL,0);
 BoundingBox* b=bridge.start()->getPieces()->front()->getBoundingBox();
 int cx=(b->x0+b->x1)/2,cz=(b->z0+b->z1)/2,cy=b->y0+5;
 bool tableBlaze=false;
 for(int i=0;i<256;++i) {
  auto data=level.getRandomMobSpawnAt(MobCategory::monster,cx,cy,cz);
  REQUIRE(data.isValid());
  REQUIRE(data.mobClassId==MobTypes::Blaze || data.mobClassId==MobTypes::PigZombie || data.mobClassId==MobTypes::LavaSlime);
  if(data.mobClassId==MobTypes::Blaze) tableBlaze=true;
 }
 REQUIRE(tableBlaze);
 for(int i=0;i<256;++i) REQUIRE(level.getRandomMobSpawnAt(MobCategory::monster,4,64,4).mobClassId!=MobTypes::Blaze);
 // Disable all block spawners: natural Blaze must come through MobSpawner::tick.
 std::vector<TileEntity*> specials=level.tileEntities;
 for(TileEntity* te:specials) if(te && level.getTile(te->x,te->y,te->z)==Tile::mobSpawner->id) level.setTile(te->x,te->y,te->z,0);
 // Regular test platforms within the actual StartPiece volume increase valid
 // sampling positions without mocking caps/collisions/factory/generator lookup.
 for(int x=b->x0+2;x<b->x1-1;++x) for(int z=b->z0+2;z<b->z1-1;++z) for(int y=b->y0;y<=b->y1;++y)
  level.setTileNoUpdate(x,y,z,(y-b->y0)%3==0?Tile::netherBrick->id:0);
 Player* player=new Player(&level,false);
 player->moveTo(cx>128?cx-48:cx+48,cy,cz,0,0);REQUIRE(level.addEntity(player));
 level.difficulty=0;REQUIRE(MobSpawner::tick(&level,true,false)==0);
 level.difficulty=2;bool naturalBlaze=false;
 for(int i=0;i<4000 && !naturalBlaze;++i) {
  MobSpawner::tick(&level,true,false);
  for(Entity* e:level.entities) if(e && e->getEntityTypeId()==MobTypes::Blaze) naturalBlaze=true;
  clearEnemies(level);
 }
 REQUIRE(naturalBlaze);
 level.detachEntityForTransfer(player);delete player;
 puts("PASS strict chest removal/legacy retention and natural fortress Blaze with block spawners disabled");
}
