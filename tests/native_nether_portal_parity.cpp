#include "network/RakNetInstance.h"
#include "world/level/Level.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/storage/LevelData.h"
#include "world/level/material/Material.h"
#include "world/level/tile/Tile.h"
#include "world/level/tile/entity/TileEntity.h"
#include "world/level/tile/entity/ChestTileEntity.h"
#include "world/level/biome/Biome.h"
#include "world/level/portal/PortalForcer.h"
#include "world/entity/MobCategory.h"
#include "world/entity/player/Player.h"
#include "world/item/Item.h"
#include <cassert>
#include <cstdio>
static RakNetInstance wire;
static Level* make(int dim=0) {
 auto* l=new Level(new MemoryLevelStorage(),"portal-parity",LevelSettings(12345L,GameType::Survival),LGV_ORIGINAL,Dimension::getNew(dim));
 l->raknetInstance=&wire;l->setUpdateLights(false);l->difficulty=2;return l;
}
int main() {
 setbuf(stdout,NULL);Mth::initMth();Material::initMaterials();MobCategory::initMobCategories();Tile::initTiles();Item::initItems();Biome::initBiomes();TileEntity::initTileEntities();
 LevelSettings settings(2,GameType::Survival);assert(settings.getHellScale()==3);
 LevelData data(settings,"new");assert(data.getNativeNetherGenerationVersion()==1&&data.getHellScale()==3);
 data.setHellScale(5);CompoundTag* tag=data.createTag();LevelData reopen(tag);assert(reopen.getHellScale()==5&&reopen.getNativeNetherGenerationVersion()==1);tag->deleteChildren();delete tag;
 LevelData copy(reopen);LevelData assigned;assigned=copy;assert(assigned.getHellScale()==5&&assigned.getNativeNetherGenerationVersion()==1);
 CompoundTag legacy;legacy.putLong("RandomSeed",12345);LevelData old(&legacy);assert(old.getHellScale()==8&&old.getNativeNetherGenerationVersion()==0);old.setHellScale(99);assert(old.getHellScale()==8);old.setHellScale(-1);assert(old.getHellScale()==3);
 puts("PASS saved world policy/scale round trip, copies, clamps and missing-tag legacy preservation");
 auto* l=make();for(int x=8;x<70;++x)for(int z=8;z<70;++z){for(int y=64;y<104;++y)l->setTileNoUpdate(x,y,z,0);l->setTileNoUpdate(x,63,z,1);}
 l->setTileNoUpdate(33,64,32,57);l->setTileNoUpdate(32,64,33,Tile::chest->id);
 auto* chest=dynamic_cast<ChestTileEntity*>(l->getTileEntity(32,64,33));assert(chest);ItemInstance stack(264,3,0);chest->setItem(0,&stack);
 assert(l->getTileEntity(32,64,33)==chest&&chest->getItem(0)->id==264&&chest->getItem(0)->count==3);
 l->setTileNoUpdate(32,65,32,Tile::unbreakable->id);
 Vec3 arrival;assert(PortalForcer::prepare(l,32.5f,64,32.5f,arrival));
 assert(l->getTile(33,64,32)==57&&l->getTile(32,65,32)==Tile::unbreakable->id);
 assert(l->getTileEntity(32,64,33)==chest&&chest->getItem(0)->id==264&&chest->getItem(0)->count==3);
 Vec3 same;assert(PortalForcer::find(l,arrival.x,arrival.y,arrival.z,same));assert(same.x==arrival.x&&same.y==arrival.y&&same.z==arrival.z);
 puts("PASS portal complete-volume preflight preserves diamond, bedrock, chest identity and contents");
 auto* blocked=make(-1);for(int x=11;x<=54;++x)for(int z=11;z<=54;++z)for(int y=0;y<Level::DEPTH;++y)blocked->setTileNoUpdate(x,y,z,Tile::unbreakable->id);
 assert(!PortalForcer::prepare(blocked,32.5f,64,32.5f,same));
 for(int x=16;x<=49;++x)for(int z=16;z<=49;++z)for(int y=0;y<Level::DEPTH;++y)assert(blocked->getTile(x,y,z)==Tile::unbreakable->id);
 assert(PortalForcer::clamp(blocked,100000)<LEVEL_WIDTH);
 puts("PASS impossible portal site fails without mutation; finite Nether bounds retained");
 // Actual authoritative player's cooldown drains in reference 10-tick range.
 auto* p=new Player(l,false);p->moveTo(12.5f,64,12.5f,0,0);l->addEntity(p);p->changingDimensionDelay=10;
 for(int i=0;i<10;++i)p->tick();assert(p->changingDimensionDelay==0);
 puts("PASS actual Player exit cooldown expires after ten ticks");
}
