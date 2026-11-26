#include "network/RakNetInstance.h"
#include "world/level/Level.h"
#include "world/level/LevelListener.h"
#include "world/level/LevelSettings.h"
#include "world/level/dimension/Dimension.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/material/Material.h"
#include "world/level/tile/Tile.h"
#include "world/level/biome/Biome.h"
#include "world/entity/MobCategory.h"
#include "world/entity/monster/Blaze.h"
#include "world/entity/monster/Ghast.h"
#include "world/entity/monster/LavaSlime.h"
#include "world/entity/player/Player.h"
#include "world/item/Item.h"
#include <cassert>
#include <cmath>
#include <iostream>
struct Event {std::string name;float x,y,z,volume,pitch;};
struct Capture : LevelListener {
    std::vector<Event> events;
    void playSound(const std::string& n,float x,float y,float z,float v,float p) override {events.push_back({n,x,y,z,v,p});}
};
struct TestSlime:Slime {using Slime::Slime;void jumpAudio(){onGround=true;jumpDelay=0;updateAi();}};
struct TestMagma:LavaSlime {using LavaSlime::LavaSlime;void jumpAudio(){onGround=true;jumpDelay=0;updateAi();}};
struct TestGhast:Ghast {using Ghast::Ghast;void warn(int id){targetId=id;retargetTime=100;charge=10;updateAi();}void shoot(int id){targetId=id;retargetTime=100;charge=19;updateAi();}};
int main(){
    Mth::initMth();Material::initMaterials();MobCategory::initMobCategories();Tile::initTiles();Item::initItems();Biome::initBiomes();
    Level level(new MemoryLevelStorage(),"audio-fixture",LevelSettings(12345L,GameType::Survival),LGV_ORIGINAL,Dimension::getNew(0));
    RakNetInstance wire;level.raknetInstance=&wire;level.difficulty=2;level.setUpdateLights(false);
    for(int cx=0;cx<4;++cx)for(int cz=0;cz<4;++cz)level.getChunk(cx,cz);
    for(int x=0;x<48;++x)for(int z=0;z<48;++z){for(int y=64;y<96;++y)level.setTileNoUpdate(x,y,z,0);level.setTileNoUpdate(x,63,z,1);}
    Capture capture;level.addListener(&capture);
    for(int size:{1,2,4}){
        TestSlime slime(&level);slime.moveTo(16,64,16,0,0);slime.setSlimeSize(size);capture.events.clear();slime.jumpAudio();
        assert(capture.events.size()==(size>1?1u:0u));
        if(size>1){const auto&e=capture.events.back();assert(e.name=="mob.slime.big" && std::fabs(e.volume-size*.4f)<.0001f && e.pitch>=.64f && e.pitch<=.96f);}
        TestMagma magma(&level);magma.moveTo(16,64,16,0,0);magma.setSlimeSize(size);capture.events.clear();magma.jumpAudio();
        assert(capture.events.size()==(size>1?1u:0u));
        if(size>1){const auto&e=capture.events.back();assert(e.name=="mob.magmacube.big" && e.pitch>=.64f && e.pitch<=.96f);}
        slime.moveTo(16,64,16,0,0);slime.onGround=false;slime.yd=-.1f;capture.events.clear();slime.tick();
        assert(slime.onGround);
        unsigned lands=0;for(const auto&e:capture.events)if(e.name=="mob.slime.big" || e.name=="mob.slime.small") {assert(e.pitch>=1.f && e.pitch<=1.5f && std::fabs(e.volume-size*.4f)<.0001f);++lands;}
        assert(lands==(size>2?1u:0u));
        magma.moveTo(16,64,16,0,0);magma.onGround=false;magma.yd=-.1f;capture.events.clear();magma.tick();
        assert(magma.onGround);lands=0;
        for(const auto&e:capture.events)if(e.name=="mob.magmacube.big" || e.name=="mob.magmacube.small") {assert(e.pitch>=1.f && e.pitch<=1.5f);++lands;}
        assert(lands==1);
    }
    auto* p=new Player(&level,false);p->moveTo(28,70,24,0,0);level.addEntity(p);
    TestGhast ghast(&level);ghast.moveTo(16.25f,70.75f,24.125f,0,0);
    capture.events.clear();ghast.warn(p->entityId);ghast.shoot(p->entityId);
    assert(capture.events.size()==2);
    assert(capture.events[0].name=="mob.ghast.charge" && capture.events[1].name=="mob.ghast.fireball");
    for(const auto&e:capture.events)assert(e.volume==2 && e.pitch>=.8f && e.pitch<=1.2f && e.x==16.5f && e.y==70.5f && e.z==24.5f);
    Blaze blaze(&level);blaze.moveTo(20,70,20,0,0);blaze.random.setSeed(42);capture.events.clear();
    for(int i=0;i<240;++i)blaze.aiStep();
    unsigned fires=0;for(const auto&e:capture.events)if(e.name=="fire.fire"){assert(e.volume>=1 && e.volume<2 && e.pitch>=.3f && e.pitch<1 && e.x==blaze.x+.5f);++fires;}
    assert(fires>0);
    TestSlime attacker(&level);attacker.setSlimeSize(4);attacker.moveTo(28,70,24,0,0);
    capture.events.clear();int health=p->health;attacker.playerTouch(p);assert(p->health<health);
    unsigned attacks=0;for(const auto&e:capture.events)if(e.name=="mob.slimeattack"){assert(e.volume==1 && e.pitch>=.8f && e.pitch<=1.2f);++attacks;}assert(attacks==1);
    // A second contact rejected by normal hurt immunity must not emit attack audio.
    capture.events.clear();attacker.playerTouch(p);for(const auto&e:capture.events)assert(e.name!="mob.slimeattack");
    level.removeListener(&capture);
    std::cout<<"PASS actual entities: Slime/Magma jump+landing size conditions/volume/pitch; successful-hit-only slime attack; Ghast warning/fire integer centers/volume2/pitch; Blaze ambient trigger\n";
}
