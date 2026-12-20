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
#include "client/renderer/gles.h"
#include "client/model/WitherModel.h"
#include "client/model/geom/Cube.h"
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

// Harness stub: gles.cpp (anGenBuffers) is not in the server object set and
// --unresolved-symbols=ignore-all would resolve it to NULL, crashing
// ModelPart::_init. Geometry checks only need construction, not GL state.
void anGenBuffers(GLsizei n, GLuint* buffers) {
    for(GLsizei i=0;i<n;++i)buffers[i]=(GLuint)(i+1);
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

    // 6. WitherModel geometry: hangs from origin (y>=0), vanilla sizes, no
    //    double-offset (all parts at origin). Derived from part->cubes->extents.
    {
        WitherModel m;
        assert(m.body.x==0&&m.body.y==0&&m.body.z==0 && "body part at origin");
        assert(m.head1.x==0&&m.head1.y==0&&m.head1.z==0 && "head1 part at origin");
        assert(m.head2.x==0&&m.head2.y==0&&m.head2.z==0 && "head2 part at origin");
        assert(m.head3.x==0&&m.head3.y==0&&m.head3.z==0 && "head3 part at origin");
        int cubes=0; float minY=1e9f, maxY=-1e9f;
        for(ModelPart* p : {&m.body,&m.head1,&m.head2,&m.head3})
            for(Cube* c : p->cubes) {
                ++cubes;
                if(c->minY()<minY)minY=c->minY();
                if(c->maxY()>maxY)maxY=c->maxY();
            }
        assert(cubes==9 && "9 cubes (bar+spine+3ribs+neck+3heads)");
        assert(minY>=-0.01f && "model hangs from origin (no negative y)");
        // Vanilla geo spans y[7.1,28]; TCPE hangs from origin (cf. GhastModel
        // body y[0,16], tentacles y=15->~25). y_tcpe=28-vanilla_top => span
        // y[0,20.9], lifted by MobRenderer's -24*ascale origin raise.
        assert(maxY>19.0f && "model spans ~21 units tall (hangs from origin)");
        // Center head 8^3, side heads 6^3 (vanilla sizes).
        assert(m.head1.cubes.size()==1 && m.head2.cubes.size()==1 && m.head3.cubes.size()==1);
        assert(m.head1.cubes[0]->maxX()-m.head1.cubes[0]->minX()==8 && "center head 8 wide");
        assert(m.head2.cubes[0]->maxX()-m.head2.cubes[0]->minX()==6 && "side head 6 wide");
        printf("PASS 6: WitherModel geometry y[%.1f,%.1f], 9 cubes, 8/6/6 heads\n",minY,maxY);
        pass++;
    }

    printf("\n%d/6 behavioral checks PASS (ad-hoc verification, not a suite run)\n",pass);
    return pass==6?0:1;
}