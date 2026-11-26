#include "world/level/Level.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/material/Material.h"
#include "world/level/tile/Tile.h"
#include "world/level/tile/entity/TileEntity.h"
#include "world/level/tile/entity/ChestTileEntity.h"
#include "world/level/tile/entity/FurnaceTileEntity.h"
#include "world/level/tile/entity/BrewingStandTileEntity.h"
#include "world/level/tile/entity/MobSpawnerTileEntity.h"
#include "world/level/biome/Biome.h"
#include "world/entity/MobCategory.h"
#include "world/item/Item.h"
#include "world/level/levelgen/NetherBridgePieces.h"
#include "world/level/levelgen/NetherBridgeRandom.h"
#include "world/level/levelgen/BoundingBox.h"
#include <cassert>
#include <cstdio>
struct GuardPiece:NetherBridgePieces::BridgeStraight {
 static Random* legacy(){static Random r(0);return &r;}
 GuardPiece():BridgeStraight(0,legacy(),new BoundingBox(32,60,32,48,80,48),0){}
 using StructurePiece::getWorldX;using StructurePiece::getWorldY;using StructurePiece::getWorldZ;
 bool postProcess(Level*,Random*,BoundingBox*)override{return true;}
 void overwrite(Level* l,int x,int y,int z,bool base){BoundingBox clip(0,0,0,255,127,255);if(base)StructurePiece::placeBlock(l,112,0,x,y,z,&clip);else placeBlock(l,112,0,x,y,z,&clip);}
};
int main(){
 Mth::initMth();Material::initMaterials();MobCategory::initMobCategories();Tile::initTiles();Item::initItems();Biome::initBiomes();TileEntity::initTileEntities();
 LevelSettings settings(4,GameType::Survival,LGV_ORIGINAL);settings.setNativeNetherGenerationVersion(0);
 auto* level=new Level(new MemoryLevelStorage(),"te-guard",settings,LGV_ORIGINAL,Dimension::getNew(-1));level->setUpdateLights(false);
 GuardPiece piece;ReferenceNether::Random random(5);NetherBridgeRandomScope scope(&random);
 int ids[]={54,61,117,52};
 for(int i=0;i<4;++i){int x=2+i*3,y=2,z=2;int wx=piece.getWorldX(x,z),wy=piece.getWorldY(y),wz=piece.getWorldZ(x,z);
  level->setTileAndData(wx,wy,wz,ids[i],0);auto* before=level->getTileEntity(wx,wy,wz);assert(before);
  ItemInstance valuable(264,3,0);
  if(auto* chest=dynamic_cast<ChestTileEntity*>(before))chest->setItem(0,&valuable);
  if(auto* furnace=dynamic_cast<FurnaceTileEntity*>(before))furnace->setItem(0,&valuable);
  if(auto* stand=dynamic_cast<BrewingStandTileEntity*>(before)){ItemInstance potion(373,1,8195);stand->setItem(0,&potion);}
  if(auto* spawner=dynamic_cast<MobSpawnerTileEntity*>(before))spawner->setEntityType(MobTypes::PigZombie);
  piece.overwrite(level,x,y,z,false);piece.overwrite(level,x,y,z,true);
  assert(level->getTile(wx,wy,wz)==ids[i]&&level->getTileEntity(wx,wy,wz)==before);
  if(auto* chest=dynamic_cast<ChestTileEntity*>(before))assert(chest->getItem(0)->id==264&&chest->getItem(0)->count==3);
  if(auto* furnace=dynamic_cast<FurnaceTileEntity*>(before))assert(furnace->getItem(0)->id==264&&furnace->getItem(0)->count==3);
  if(auto* stand=dynamic_cast<BrewingStandTileEntity*>(before))assert(stand->getItem(0)->id==373&&stand->getItem(0)->getAuxValue()==8195);
  if(auto* spawner=dynamic_cast<MobSpawnerTileEntity*>(before))assert(spawner->entityType==MobTypes::PigZombie);
 }
 std::puts("PASS strict fortress drawing preserves actual chest, furnace, brewing inventory and existing spawner through derived/base placement");
}
