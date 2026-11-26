// Reference: HellDimension.cpp/MAX_BRIGHTNESS=15; PigZombie.cpp bb->grow(32,32,32);
// NetherStalkTile.cpp SHAPE_ROWS. Link against fresh production server objects.
#include "network/RakNetInstance.h"
#include "world/level/Level.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/material/Material.h"
#include "world/level/tile/Tile.h"
#include "world/level/biome/Biome.h"
#include "world/entity/MobCategory.h"
#include "world/entity/monster/PigZombie.h"
#include "world/entity/player/Player.h"
#include "world/item/Item.h"
#include <cassert>
#include <cmath>
#include <cstdio>
int main() {
 Mth::initMth();Material::initMaterials();MobCategory::initMobCategories();Tile::initTiles();Item::initItems();Biome::initBiomes();
 auto*l=new Level(new MemoryLevelStorage(),"presentation-cpu",LevelSettings(12345L,GameType::Survival),LGV_ORIGINAL,Dimension::getNew(0));
 static RakNetInstance wire;l->raknetInstance=&wire;l->setUpdateLights(false);l->difficulty=2;
 auto*hell=Dimension::getNew(-1);hell->init(l);
 for(int i=0;i<16;++i) {const float v=1-i/15.f;const float expected=((1-v)/(v*3+1))*.9f+.1f;assert(std::abs(hell->brightnessRamp[i]-expected)<1e-6f);}
 assert(hell->brightnessRamp[15]==1.f);assert(hell->brightnessRamp[0]==.1f);
 const Vec3 fog=hell->getFogColor(0,0);assert(fog.x==.2f&&fog.y==.03f&&fog.z==.03f);
 auto*wart=Tile::tiles[115];assert(wart&&wart->getRenderShape()==Tile::SHAPE_ROWS);
 const int base=wart->getTexture(0,0);assert(wart->getTexture(0,1)==base+1&&wart->getTexture(0,2)==base+1&&wart->getTexture(0,3)==base+2);
 auto*p=new Player(l,false);p->moveTo(48,64,48,0,0);l->addEntity(p);
 auto*victim=new PigZombie(l);victim->moveTo(48,64,48,0,0);l->addEntity(victim);
 auto pig=[&](float x,float y,float z){auto*m=new PigZombie(l);m->moveTo(x,y,z,0,0);l->getChunk(int(x)/16,int(z)/16);l->addEntity(m);return m;};
 auto*twenty=pig(68,64,48);auto*xInside=pig(80.5f,64,48);auto*xOutside=pig(81,64,48);
 auto*zInside=pig(48,64,15.5f);auto*zOutside=pig(48,64,15);
 auto*yInside=pig(48,95,48);auto*yOutside=pig(48,99,48);
 assert(victim->hurt(p,1));
 for(auto*m:{twenty,xInside,zInside,yInside})assert(m->getAttackTarget()==p);
 for(auto*m:{xOutside,zOutside,yOutside})assert(m->getAttackTarget()==nullptr);
 puts("PASS 16 reference light entries/full brightness/fog, wart rows/stage UV, PigZombie grown-box horizontal edges and vertical separation");
}
