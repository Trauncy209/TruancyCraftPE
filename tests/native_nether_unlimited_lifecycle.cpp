#include "native_nether_lifecycle_fixture.h"
int main(int argc,char** argv) {
    assert(argc==3);initNativeFixture();NativeIdleInput input;
    auto* app=new NinecraftApp();
    const bool write=std::string(argv[1])=="write";
    auto* world=new ServerLevel(new ExternalFileLevelStorage("unlimited",argv[2]),"Unlimited lifecycle",
        LevelSettings(12345L,GameType::Survival),LGV_INFINITE,Dimension::getNew(0));
    world->setUpdateLights(false);app->level=world;
    auto* player=new LocalPlayer(app,world,NULL,0,false);player->name="UnlimitedLifecycle";player->input=&input;app->player=player;
    if(write) {
        Vec3 source;assert(PortalForcer::prepare(world,-1600.5f,72,2640.5f,source));
        player->moveTo(source.x,source.y,source.z,0,0);world->addEntity(player);
        app->changeDimension(-1);
        assert(app->netherLevel&&app->level==app->netherLevel);
        assert(app->level->getLevelData()->getGeneratorVersion()==LGV_INFINITE);
        assert(player->x<0&&player->z>256);
        app->level->setUpdateLights(false);
        assert(app->level->setTileAndData(-315,90,661,41,3));
        ItemInstance rods(Item::blazeRod->id,7,0);player->inventory->clearInventory();player->inventory->add(&rods);
        player->health=13;player->setPos(-315.5f,92,661.5f);
        app->saveNativeWorlds();delete app;
        puts("PASS Unlimited actual application transfer beyond finite edge and negative block/player save");
    } else {
        world->loadEntities();assert(app->loadNativePlayer());
        assert(app->level->dimension->id==-1&&player->dimension==-1);
        assert(app->level->getLevelData()->getGeneratorVersion()==LGV_INFINITE);
        assert(player->x==-315.5f&&player->y==92&&player->z==661.5f&&player->health==13);
        assert(app->level->getTile(-315,90,661)==41&&app->level->getData(-315,90,661)==3);
        assert(app->overworldLevel->getLevelData()->nativePortalLinks.size()==1);
        auto link=app->overworldLevel->getLevelData()->nativePortalLinks[0];
        player->moveTo(link.nether.x,link.nether.y,link.nether.z,0,0);
        app->changeDimension(0);
        assert(app->level==app->overworldLevel&&player->dimension==0);
        assert(player->x<0&&player->z>256);
        assert(std::abs(player->x-link.overworld.x)<3&&std::abs(player->z-link.overworld.z)<3);
        app->saveNativeWorlds();app->closeNativeWorlds();delete app;
        puts("PASS Unlimited independent-process reopen, signed terrain/data/player state, linked return and teardown");
    }
}
