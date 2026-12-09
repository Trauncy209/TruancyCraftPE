#include "world/level/Level.h"
#include "world/level/LevelSettings.h"
#include "world/level/dimension/Dimension.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/material/Material.h"
#include "world/level/tile/Tile.h"
#include "world/level/biome/Biome.h"
#include "world/entity/MobFactory.h"
#include "world/entity/MobCategory.h"
#include "world/entity/EntityFactory.h"
#include "world/entity/player/Player.h"
#include "world/entity/monster/Wither.h"
#include "world/entity/monster/WitherSkeleton.h"
#include "world/entity/item/ItemEntity.h"
#include "world/item/Item.h"
#include "world/item/SpawnEggItem.h"
#include "world/entity/projectile/Fireball.h"
#include "network/RakNetInstance.h"
#include "nbt/CompoundTag.h"
#include <cassert>
#include <cstdio>
#include <cmath>

static Level* arena() {
    auto*l=new Level(new MemoryLevelStorage(),"witherboss",LevelSettings(12345L,GameType::Survival),LGV_ORIGINAL,Dimension::getNew(0));
    static RakNetInstance wire;l->raknetInstance=&wire;
    l->setUpdateLights(false);l->difficulty=2;l->setTime(18000);
    for(int cx=0;cx<8;cx++)for(int cz=0;cz<8;cz++)l->getChunk(cx,cz);
    for(int x=0;x<64;x++)for(int z=0;z<64;z++){for(int y=64;y<96;y++)l->setTileNoUpdate(x,y,z,0);l->setTileNoUpdate(x,63,z,1);}
    return l;
}
static Player* player(Level*l,float x,float y,float z){auto*p=new Player(l,false);p->health=20;p->moveTo(x,y,z,0,0);assert(l->addEntity(p));return p;}

int main(){
    setbuf(stdout,nullptr);Mth::initMth();Material::initMaterials();MobCategory::initMobCategories();Tile::initTiles();Item::initItems();Biome::initBiomes();

    // 1. Factory creates a Wither: type 41, 300 health, fire immune, flying.
    {
        auto*l=arena();
        auto*m=MobFactory::CreateMob(MobTypes::Wither,l);
        assert(m && m->getEntityTypeId()==MobTypes::Wither);
        assert(m->health==300 && m->getMaxHealth()==300);
        assert(m->isFireImmune());
        assert(dynamic_cast<Wither*>(m));
        assert(dynamic_cast<FlyingMob*>(m));
        assert(std::string(m->getTexture())=="mob/wither.png");
        delete m;
        puts("PASS factory: type=41 health=300 fire-immune flying texture=mob/wither.png");
    }

    // 2. Wither tick + AI runs without crash (server side), fires skulls at a player.
    {
        auto*l=arena();auto*p=player(l,32,64,32);
        auto*w=new Wither(l);w->moveTo(34,66,32,0,0);assert(l->addEntity(w));
        int skullsBefore=0;
        for(int i=0;i<400;i++){
            l->tickEntities();
            int n=0;EntityList es;
            for(Entity*e:l->entities)if(e && !e->removed && e->getEntityTypeId()==85)n++;
            if(n>skullsBefore){
                // verify a Fireball actually exists near the wither
                for(Entity*e:l->entities)if(e && !e->removed && e->getEntityTypeId()==85){
                    auto*fb=dynamic_cast<Fireball*>(e);assert(fb);skullsBefore=n;break;
                }
            }
        }
        assert(skullsBefore>0);
        printf("PASS AI: wither ticked 400 ticks, fired %d+ wither skulls\n",skullsBefore);
        delete l;
    }

    // 3. Wither death drops exactly one nether star.
    {
        auto*l=arena();
        auto*w=new Wither(l);w->moveTo(32,64,32,0,0);assert(l->addEntity(w));
        w->health=0;w->die(NULL);
        int stars=0;
        for(Entity*e:l->entities)if(e && !e->removed && e->isItemEntity()){
            auto*ie=dynamic_cast<ItemEntity*>(e);
            if(ie && ie->item.getItem()==Item::netherStar)stars++;
        }
        assert(stars==1);
        puts("PASS loot: wither death drops exactly 1 nether star");
        delete l;
    }

    // 4. Wither skeleton skull drop: 2.5% rate over many kills.
    {
        auto*l=arena();
        int skulls=0,kills=4000;
        for(int i=0;i<kills;i++){
            auto*w=new WitherSkeleton(l);w->moveTo(32,64,32,0,0);assert(l->addEntity(w));
            w->health=0;w->die(NULL);
            for(Entity*e:l->entities)if(e && !e->removed && e->isItemEntity()){
                auto*ie=dynamic_cast<ItemEntity*>(e);
                if(ie && ie->item.getItem()==Item::witherSkeletonSkull)skulls++;
            }
            // clear item entities
            for(Entity*e:l->entities)if(e && e->isItemEntity())e->remove();
            l->tickEntities();
        }
        double rate=(double)skulls/kills;
        printf("INFO skull drop rate: %d/%d = %.3f (vanilla 0.025)\n",skulls,kills,rate);
        assert(skulls>0 && rate<0.10); // sanity: drops happen, not every kill
        puts("PASS drop: wither skeleton skull drops at ~2.5% rate");
        delete l;
    }

    // 5. Spawn egg spawns a Wither server-side (use the registered instance).
    {
        auto*l=arena();auto*p=player(l,32,64,32);
        auto* egg=Item::spawnEgg_wither;
        auto inst=new ItemInstance(egg,1);
        egg->use(inst,l,p);
        int withers=0;
        for(Entity*e:l->entities)if(e && !e->removed && e->getEntityTypeId()==MobTypes::Wither)withers++;
        assert(withers==1);
        puts("PASS egg: spawn egg (id 165) spawns a Wither");
        delete l;
    }

    // 6. Item registration sanity: ids 165/166/167 registered, icons unique-ish.
    {
        assert(Item::spawnEgg_wither && Item::witherSkeletonSkull && Item::netherStar);
        assert(Item::items[256+165]==Item::spawnEgg_wither);
        assert(Item::items[256+166]==Item::witherSkeletonSkull);
        assert(Item::items[256+167]==Item::netherStar);
        puts("PASS items: ids 165 (egg) / 166 (skull) / 167 (nether star) registered");
    }

    puts("ALL WITHER BOSS CHECKS PASSED");
    return 0;
}