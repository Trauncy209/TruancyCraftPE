#include "native_nether_lifecycle_fixture.h"
#include <string>
static void checkTerrainAndEntities(NinecraftApp* app) {
    for(int dim:{0,-1}) {
        Level* l=app->getNativeDimension(dim); assert(l);
        assert(dynamic_cast<ExternalFileLevelStorage*>(l->getLevelStorage()));
        assert(l->getTile(140,90,140)==(dim==0?57:41));
        assert(l->getData(140,90,140)==(dim==0?2:3));
        int items=0;
        for(Entity* e:l->entities)if(e->isItemEntity()){
            auto* item=static_cast<ItemEntity*>(e);
            assert(item->item.id==3&&item->item.count==(dim==0?17:23));
            assert(item->age==123&&item->x==140.5f&&item->z==140.5f);
            ++items;
        }
        assert(items==1);
    }
}
int main(int argc,char** argv) {
    assert(argc==3);initNativeFixture();NativeIdleInput input;
    auto* app=new NinecraftApp();std::string phase=argv[1];
    LocalPlayer* p=openNativeFixture(app,argv[2],&input,phase!="write");
    if(phase=="write") {
        Vec3 source;
        assert(PortalForcer::prepare(app->level,240.5f,64.f,240.5f,source));
        p->moveTo(source.x,source.y,source.z,0,0);
        for(int dim:{0,-1}) {
            if(dim==-1)app->changeDimension(dim);
            Level* l=app->level;
            assert(l->dimension->id==dim);
            assert(l->setTileAndData(140,90,140,dim==0?57:41,dim==0?2:3));
            auto* item=new ItemEntity(l,140.5f,92.f,140.5f,ItemInstance(3,dim==0?17:23,0));
            item->age=123;l->addEntity(item);
        }
        p->inventory->clearInventory(); ItemInstance wood(17,37,0),dirt(3,8,0);
        p->inventory->setItem(9,&wood);p->inventory->setItem(15,&dirt);
        assert(p->inventory->moveToSelectionSlot(5,9,false));
        assert(p->inventory->moveToSelectionSlot(2,15,false));p->inventory->selectSlot(5);
        p->setPos(12.25f,80.75f,14.5f);p->health=13;
        app->saveNativeWorlds();
    } else {
        const int expected=phase=="nether"?-1:0;
        assert(p->dimension==expected&&app->level->dimension->id==expected);
        assert(p->x==12.25f&&p->y==80.75f&&p->z==14.5f&&p->health==13);
        assert(p->inventory->selected==5&&!p->inventory->getLinked(0));
        assert(p->inventory->getLinked(5)&&p->inventory->getLinked(5)->id==17&&p->inventory->getLinked(5)->count==37);
        assert(p->inventory->getLinked(2)&&p->inventory->getLinked(2)->id==3&&p->inventory->getLinked(2)->count==8);
        assertMembership(app);checkTerrainAndEntities(app);
        assert(app->overworldLevel->getLevelData()->nativePortalLinks.size()==1);
        if(phase=="nether") {
            const auto link=app->overworldLevel->getLevelData()->nativePortalLinks[0];
            p->moveTo(link.nether.x,link.nether.y,link.nether.z,0,0);
            app->changeDimension(0);assert(app->level->dimension->id==0);
            assert(std::abs(p->x-link.overworld.x)<3&&std::abs(p->z-link.overworld.z)<3);
            p->setPos(12.25f,80.75f,14.5f);app->saveNativeWorlds();
        }
    }
    if (phase == "write") {
        // Exercise shutdown with BOTH live dimensions still attached. The next
        // independent process must read the destructor's durable snapshot.
        delete app;
    } else {
        app->saveNativeWorlds();app->closeNativeWorlds();
        assert(!app->level&&!app->player&&!app->netherLevel&&!app->overworldLevel);
        delete app;
    }
    printf("PASS durable separate-process %s: both dimensions' edited chunks/data/entities and local dimension/inventory/health/exact XYZ; close/destructor\n",phase.c_str());
}
