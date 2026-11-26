#ifndef NATIVE_NETHER_LIFECYCLE_FIXTURE_H
#define NATIVE_NETHER_LIFECYCLE_FIXTURE_H
#include "NinecraftApp.h"
#include "client/player/LocalPlayer.h"
#include "client/player/input/IMoveInput.h"
#include "world/level/Level.h"
#include "world/level/LevelSettings.h"
#include "world/level/chunk/LevelChunk.h"
#include "world/level/storage/ExternalFileLevelStorage.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/tile/Tile.h"
#include "world/level/tile/entity/TileEntity.h"
#include "world/level/material/Material.h"
#include "world/level/biome/Biome.h"
#include "world/level/portal/PortalForcer.h"
#include "world/entity/MobCategory.h"
#include "world/entity/player/Inventory.h"
#include "world/entity/item/ItemEntity.h"
#include "world/item/Item.h"
#include "server/ServerLevel.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cmath>
#include <unistd.h>
inline void initNativeFixture() {
    setbuf(stdout,NULL); Mth::initMth(); Material::initMaterials();
    MobCategory::initMobCategories(); Tile::initTiles(); Biome::initBiomes(); Item::initItems();TileEntity::initTileEntities();
}
class NativeIdleInput : public IMoveInput { public: NativeIdleInput() {} };
inline LocalPlayer* openNativeFixture(NinecraftApp* app,const char* path,IMoveInput* input,bool restore) {
    assert(!app->level&&!app->overworldLevel&&!app->netherLevel);
    auto* storage=new ExternalFileLevelStorage("fixture",path);
    auto* world=new ServerLevel(storage,"fixture",LevelSettings(12345L,GameType::Survival),LGV_ORIGINAL,Dimension::getNew(0));
    world->setUpdateLights(false);
    app->level=world;
    auto* player=new LocalPlayer(app,world,NULL,0,world->getLevelData()->getGameType()==GameType::Creative);
    player->name="NativeLifecycle"; player->input=input;
    app->player=player;
    if(restore) {world->loadEntities();assert(app->loadNativePlayer());}
    else {player->moveTo(64.5f,64.f,64.5f,0,0);world->addEntity(player);}
    return player;
}
inline int chunkMembership(Level* l,Entity* p) {
    int total=0;
    // All finite-world chunks, not just the entity's current chunk coordinates.
    for(int x=0;x<CHUNK_CACHE_WIDTH;++x)for(int z=0;z<CHUNK_CACHE_WIDTH;++z) {
        if(!l->hasChunk(x,z))continue;
        LevelChunk* c=l->getChunk(x,z);
        std::vector<Entity*> members;
        c->getEntities(NULL,AABB(-32000001.f,-1024.f,-32000001.f,32000001.f,1024.f,32000001.f),members);
        total+=std::count(members.begin(),members.end(),p);
    }
    return total;
}
inline void assertMembership(NinecraftApp* app) {
    LocalPlayer* p=app->player;
    assert(p&&!p->removed&&p->health>0&&p->level==app->level&&p->inChunk);
    assert(p->dimension==app->level->dimension->id);
    for(Level* l:{app->overworldLevel?app->overworldLevel:app->level,app->netherLevel})if(l) {
        int expected=l==app->level?1:0;
        assert(std::count(l->entities.begin(),l->entities.end(),p)==expected);
        assert(std::count(l->players.begin(),l->players.end(),p)==expected);
        assert((l->getEntity(p->entityId)==p)==bool(expected));
        assert(chunkMembership(l,p)==expected);
    }
}
inline void assertArrival(NinecraftApp* app) {
    auto* p=app->player; auto* l=app->level;
    assert(l->getCubes(p,p->bb).empty());
    int x=Mth::floor(p->x),z=Mth::floor(p->z),y=Mth::floor(p->bb.y0+.01f);
    assert(l->isSolidBlockingTile(x,y-1,z));
    assert(l->getTile(x,y,z)==0||l->getTile(x,y,z)==Tile::portalTile->id);
    assert(l->getTile(x,y+1,z)==0||l->getTile(x,y+1,z)==Tile::portalTile->id);
    assert(p->xd==0&&p->yd==0&&p->zd==0&&p->fallDistance==0);
    assert(p->changingDimensionDelay>0&&p->portalTime==0&&!p->isInsidePortal);
}
#endif
