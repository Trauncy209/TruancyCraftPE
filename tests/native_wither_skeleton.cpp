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
#include "world/entity/monster/WitherSkeleton.h"
#include "world/entity/monster/Skeleton.h"
#include "world/entity/item/ItemEntity.h"
#include "world/level/levelgen/NetherBridgeFeature.h"
#include "network/RakNetInstance.h"
#include "world/item/alchemy/PotionBrewing.h"
#include "world/item/Item.h"
#include "nbt/CompoundTag.h"
#include <cassert>
#include <cstdio>
#include <cmath>
static Level* arena() {
    auto*l=new Level(new MemoryLevelStorage(),"wither",LevelSettings(12345L,GameType::Survival),LGV_ORIGINAL,Dimension::getNew(0));
    static RakNetInstance wire;l->raknetInstance=&wire;
    l->setUpdateLights(false);l->difficulty=2;l->setTime(18000);
    for(int cx=0;cx<8;++cx)for(int cz=0;cz<8;++cz)l->getChunk(cx,cz);
    for(int x=0;x<64;++x)for(int z=0;z<64;++z){for(int y=64;y<96;++y)l->setTileNoUpdate(x,y,z,0);l->setTileNoUpdate(x,63,z,1);}
    return l;
}
static Player* player(Level*l,float x,float y,float z){auto*p=new Player(l,false);p->health=20;p->moveTo(x,y,z,0,0);assert(l->addEntity(p));return p;}
int main(){
    setbuf(stdout,nullptr);Mth::initMth();Material::initMaterials();MobCategory::initMobCategories();Tile::initTiles();Item::initItems();Biome::initBiomes();
    // 1. Factory creates a WitherSkeleton with correct type, health, texture.
    {
        auto*l=arena();
        auto*m=MobFactory::CreateMob(MobTypes::WitherSkeleton,l);
        assert(m && m->getEntityTypeId()==MobTypes::WitherSkeleton);
        assert(m->health==20 && m->getMaxHealth()==20);
        assert(std::string(m->getTexture())=="mob/wither_skeleton.png");
        assert(dynamic_cast<WitherSkeleton*>(m));
        // Undead: subclass of Skeleton so potion inversion applies.
        assert(dynamic_cast<Skeleton*>(m));
        delete m;
        puts("PASS factory type/health/texture/undead-hierarchy");
    }
    // 2. Melee attack: WitherSkeleton damages player on contact (no arrows).
    {
        auto*l=arena();auto*p=player(l,24,64,24);
        auto*w=new WitherSkeleton(l);w->moveTo(25,64,24,0,0);assert(l->addEntity(w));
        for(int i=0;i<60;++i){l->tick(w,true);}
        assert(p->health<20);
        puts("PASS melee contact damage");
    }
    // 3. Death loot: coal + bones (drops are random 0-2 each, so accumulate
    //    across several kills rather than asserting a single roll).
    {
        auto*l=arena();auto*p=player(l,24,64,24);p->abilities.invulnerable=true;
        ItemInstance sword(Item::sword_emerald,1);p->inventory->add(&sword);p->inventory->selectSlot(0);
        int coal=0,bone=0;
        for(int kill=0;kill<8 && (coal==0||bone==0);++kill){
            auto*w=new WitherSkeleton(l);w->moveTo(25,64,24,0,0);assert(l->addEntity(w));
            for(int hits=0;w->health>0&&hits<40;++hits){p->attack(w);for(int i=0;i<21;++i)l->tick(w,true);}
            assert(w->health<=0);
            // Copy first: detachEntityForTransfer erases from l->entities, so
            // deleting while iterating the live vector is undefined behavior.
            std::vector<Entity*> copy=l->entities;
            for(auto*e:copy)if(auto*d=dynamic_cast<ItemEntity*>(e)){
                if(d->item.id==Item::coal->id){coal+=d->item.count;l->detachEntityForTransfer(d);delete d;}
                if(d->item.id==Item::bone->id){bone+=d->item.count;l->detachEntityForTransfer(d);delete d;}
            }
        }
        printf("wither loot coal=%d bone=%d\n",coal,bone);
        assert(coal>0 && bone>0);
        puts("PASS death loot coal+bones");
    }
    // 4. Undead potion inversion: Healing hurts, Harming heals.
    {
        auto*l=arena();
        auto*w=new WitherSkeleton(l);w->moveTo(24,64,24,0,0);assert(l->addEntity(w));
        int hp=w->health;
        w->potionEffects.add(w,NativePotionEffect(6,100,0)); // Healing
        w->potionEffects.tick(w);
        assert(w->health<hp); // undead: healing hurts
        hp=w->health;
        w->potionEffects.add(w,NativePotionEffect(7,100,0)); // Harming
        w->potionEffects.tick(w);
        assert(w->health>hp); // undead: harming heals
        puts("PASS undead potion inversion (healing hurts, harming heals)");
    }
    // 5. Nether undead do not burn in sunlight.
    {
        auto*l=arena();l->setTime(0); // daytime
        auto*w=new WitherSkeleton(l);w->moveTo(24,64,24,0,0);assert(l->addEntity(w));
        assert(!w->burnsInSunlight());
        // Overworld skeleton DOES burn.
        auto*s=new Skeleton(l);s->moveTo(26,64,24,0,0);assert(l->addEntity(s));
        assert(s->burnsInSunlight());
        puts("PASS nether undead no-burn / overworld skeleton burns");
    }
    // 6. Save/load round-trip preserves type and health.
    {
        auto*l=arena();
        auto*w=new WitherSkeleton(l);w->moveTo(24,64,24,0,0);w->health=15;
        CompoundTag t;assert(w->save(&t));
        auto*e=EntityFactory::loadEntity(&t,l);
        auto*r=dynamic_cast<WitherSkeleton*>(e);
        assert(r && r->getEntityTypeId()==MobTypes::WitherSkeleton && r->health==15);
        delete w;delete e;
        puts("PASS save/load round-trip");
    }
    // 7. Fortress bridgeEnemies includes WitherSkeleton.
    {
        NetherBridgeFeature f;
        bool found=false;
        for(auto&m:f.getBridgeEnemies())if(m.mobClassId==MobTypes::WitherSkeleton)found=true;
        assert(found);
        puts("PASS fortress bridgeEnemies includes WitherSkeleton");
    }
    // 8. Magma Cube weight raised to 20 (actually encounterable).
    {
        int weight=0;
        for(auto&m:Biome::hell->getMobs(MobCategory::monster))if(m.mobClassId==MobTypes::LavaSlime)weight=m.randomWeight;
        assert(weight==20);
        printf("magma cube weight=%d\n",weight);
        puts("PASS magma cube weight raised to 20");
    }
    puts("ALL WITHER SKELETON CHECKS PASSED");
}