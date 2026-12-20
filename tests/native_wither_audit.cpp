// Ad-hoc behavioral verification for the 0.5.26.2 Wither audit fixes.
// Exercises the real changed code paths, not a simulation.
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
#include "world/item/Item.h"
#include "world/item/SpawnEggItem.h"
#include "world/item/alchemy/NativePotionEffects.h"
#include "world/item/alchemy/PotionBrewing.h"
#include "network/RakNetInstance.h"
#include <cassert>
#include <cstdio>

static Level* arena() {
    auto*l=new Level(new MemoryLevelStorage(),"witheraudit",LevelSettings(12345L,GameType::Survival),LGV_ORIGINAL,Dimension::getNew(0));
    static RakNetInstance wire;l->raknetInstance=&wire;
    l->setUpdateLights(false);l->difficulty=2;l->setTime(18000);
    for(int cx=0;cx<8;cx++)for(int cz=0;cz<8;cz++)l->getChunk(cx,cz);
    for(int x=0;x<64;x++)for(int z=0;z<64;z++){for(int y=64;y<96;y++)l->setTileNoUpdate(x,y,z,0);l->setTileNoUpdate(x,63,z,1);}
    return l;
}

int main(){
    setbuf(stdout,nullptr);
    Mth::initMth();Material::initMaterials();MobCategory::initMobCategories();
    Tile::initTiles();Item::initItems();Biome::initBiomes();
    int pass = 0;

    // 1. WitherSkeleton carries a stone sword, not a bow.
    {
        auto*l=arena();
        auto*m=MobFactory::CreateMob(MobTypes::WitherSkeleton,l);
        auto*ws=dynamic_cast<WitherSkeleton*>(m);
        assert(ws && "WitherSkeleton created");
        ItemInstance* carried=ws->getCarriedItem();
        assert(carried && carried->count>0 && "carried item present");
        assert(carried->id==Item::sword_stone->id && "carries stone sword");
        assert(carried->id!=Item::bow->id && "not a bow");
        printf("PASS 1: WitherSkeleton carries stone sword (id %d), not bow\n",carried->id);
        pass++;
        delete l;
    }

    // 2. Wither effect (id 20) ticks and deals damage.
    {
        auto*l=arena();
        auto*m=MobFactory::CreateMob(MobTypes::WitherSkeleton,l);
        int hp0=m->health;
        m->potionEffects.add(m,NativePotionEffect(20,200,0));
        assert(m->potionEffects.has(20) && "id 20 stored");
        for(int i=0;i<160;i++)m->potionEffects.tick(m);
        assert(m->health<hp0 && "id 20 dealt damage");
        printf("PASS 2: Wither effect id 20 ticks, dealt %d damage over 160 ticks\n",hp0-m->health);
        pass++;
        delete l;
    }

    // 3. Wither effect can reduce health to death (poison id 19 cannot).
    // Note: Mob::hurt sets hurtTime (invulnerability), only decremented by
    // aiStep; this fixture ticks effects directly, so use health=1 and let
    // the first damage period be decisive.
    {
        auto*l=arena();
        auto*m=MobFactory::CreateMob(MobTypes::WitherSkeleton,l);
        m->health=1;
        m->potionEffects.add(m,NativePotionEffect(20,200,0));
        for(int i=0;i<80;i++){m->hurtTime=0;m->potionEffects.tick(m);}
        assert(m->health<=0 && "id 20 can kill");
        printf("PASS 3: Wither effect id 20 can kill (health 1->%d)\n",m->health);
        pass++;
        delete l;
    }

    // 4. Spawn egg useOn places the mob on the clicked block.
    {
        auto*l=arena();
        auto*p=new Player(l,false);p->health=20;p->moveTo(10.5,64,10.5,0,0);assert(l->addEntity(p));
        ItemInstance egg(Item::spawnEgg_wither->id,1,0);
        bool ok=Item::spawnEgg_wither->useOn(&egg,p,l,12,63,12,1,0.5f,1.0f,0.5f);
        assert(ok && "useOn returned true");
        Entity* spawned=nullptr;
        for(Entity*e:l->entities)if(e&&!e->removed&&e->getEntityTypeId()==MobTypes::Wither)spawned=e;
        assert(spawned && "wither spawned from egg");
        assert(spawned->x>11.5f&&spawned->x<13.5f && "spawned x on clicked block");
        assert(spawned->z>11.5f&&spawned->z<13.5f && "spawned z on clicked block");
        printf("PASS 4: spawn egg useOn placed wither at clicked block (x=%.1f z=%.1f)\n",spawned->x,spawned->z);
        pass++;
        delete l;
    }

    // 5. Confusion/nausea potion brews to effect id 9.
    {
        int brew=7;
        auto eff=PotionBrewing::effects(brew);
        bool found=false;
        for(auto&e:eff)if(e.id==9)found=true;
        assert(found && "kind 7 brews confusion id 9");
        printf("PASS 5: confusion/nausea brewable (kind 7 -> effect id 9)\n");
        pass++;
    }

    printf("\n%d/5 behavioral checks PASS (ad-hoc verification, not a suite run)\n",pass);
    return pass==5?0:1;
}