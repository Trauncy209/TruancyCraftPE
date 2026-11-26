// Real RakNet socket acceptance for the native survival brewing menu path.
// Run in a disposable cwd: requires one unused localhost UDP port argument.
#include "client/Minecraft.h"
#include "client/gamemode/SurvivalMode.h"
#include "server/ServerLevel.h"
#include "server/ServerPlayer.h"
#include "network/ServerSideNetworkHandler.h"
#include "network/RakNetInstance.h"
#include "network/packet/PacketInclude.h"
#include "network/packet/NativeDimensionPacket.h"
#include "world/level/storage/ExternalFileLevelStorage.h"
#include "world/level/material/Material.h"
#include "world/level/biome/Biome.h"
#include "world/level/tile/Tile.h"
#include "world/level/tile/entity/BrewingStandTileEntity.h"
#include "world/inventory/BrewingStandMenu.h"
#include "world/entity/player/Inventory.h"
#include "world/entity/MobCategory.h"
#include "world/item/Item.h"
#include <cassert>
#include <chrono>
#include <thread>
#include <functional>
#include <cstdio>
#include <cstdlib>
#include <sys/stat.h>
struct BrewingGame: Minecraft {};
struct BrewingPeer:NetEventCallback {
    RakNetInstance wire;
    RakNet::RakNetGUID server;
    int entityId=0,dimension=0,containerId=-1,openCount=0;
    unsigned epoch=0;
    uint64_t sequence=0;
    bool started=false;
    ContainerSetContentPacket inventory;
    BrewingStandTileEntity mirror;
    BrewingPeer() {mirror.clientSideOnly=true;}
    void onConnect(const RakNet::RakNetGUID& id) override {
        server=id;LoginPacket login("NativeBrewer",SharedConstants::NetworkProtocolVersion);login.nativeEntityReplication=true;wire.send(login);
    }
    void handle(const RakNet::RakNetGUID&,LoginStatusPacket* p) override {assert(p->status==0);wire.setIsLoggedIn(true);}
    NetEventCallback* routePacket(const RakNet::RakNetGUID& source,bool framed,int dim,unsigned generation,int type) override {
        if(source!=server)return NULL;
        if(type==PACKET_NATIVE_DIMENSION)return !framed&&epoch?this:NULL;
        return epoch?(framed&&dim==dimension&&generation==epoch?this:NULL):(!framed?this:NULL);
    }
    void handle(const RakNet::RakNetGUID&,StartGamePacket* p) override {
        assert(p->nativeEntityReplication);
        epoch=p->nativeEpoch;dimension=p->nativeDimension;entityId=p->entityId;started=true;
        wire.setNativeFrameState(dimension,epoch);ReadyPacket ready(ReadyPacket::READY_CLIENTGENERATION);wire.send(ready);
    }
    void handle(const RakNet::RakNetGUID&,ContainerOpenPacket* p) override {
        assert(p->type==ContainerType::BREWING_STAND);containerId=p->containerId;++openCount;
    }
    void handle(const RakNet::RakNetGUID&,ContainerSetContentPacket* p) override {
        assert(p->valid);
        if(p->containerId==0) {
            inventory=*p;
            if(p->nativeState.containerId==containerId&&p->nativeState.containerItems.size()==4)
                for(int i=0;i<4;++i)mirror.setItem(i,&p->nativeState.containerItems[i]);
        } else if(p->containerId==containerId) {
            assert(p->items.size()==4);for(int i=0;i<4;++i)mirror.setItem(i,&p->items[i]);
        }
    }
    void handle(const RakNet::RakNetGUID&,ContainerSetSlotPacket* p) override {
        if(p->containerId==containerId)mirror.setItem(p->slot,&p->item);
    }
    void handle(const RakNet::RakNetGUID&,ContainerSetDataPacket* p) override {
        if(p->containerId==containerId&&p->id==0)mirror.brewTime=p->value;
    }
    SendInventoryPacket request(int type) {
        assert(inventory.nativeState.present);
        SendInventoryPacket p;p.entityId=entityId;p.extra=0;p.hotbar=inventory.hotbar;
        p.numItems=inventory.items.size();p.items=inventory.items;
        for(int i=0;i<4;++i)p.items.push_back(inventory.nativeState.armor[i]);
        p.action.present=true;p.action.type=type;p.action.nonce=inventory.nativeState.nonce;
        p.action.sequence=++sequence;p.action.baseRevision=inventory.nativeState.revision;
        return p;
    }
};
static int count(ServerPlayer* p,int id,int aux=-1) {
    int total=0;for(int s=Inventory::MAX_SELECTION_SIZE;s<p->inventory->getContainerSize();++s) {
        ItemInstance* i=p->inventory->getItem(s);if(i&&i->id==id&&(aux<0||i->getAuxValue()==aux))total+=i->count;
    }return total;
}
int main(int argc,char** argv) {
    assert(argc==2);setbuf(stdout,NULL);
    Mth::initMth();Material::initMaterials();MobCategory::initMobCategories();Tile::initTiles();Item::initItems();Biome::initBiomes();TileEntity::initTileEntities();
    mkdir("world",0700);
    auto* game=new BrewingGame();delete game->raknetInstance;game->raknetInstance=new RakNetInstance();game->gameMode=new SurvivalMode(game);
    auto* root=new ServerLevel(new ExternalFileLevelStorage("world","world"),"brewing-LAN",LevelSettings(12345,GameType::Survival),LGV_ORIGINAL,Dimension::getNew(0));
    root->setUpdateLights(false);root->setSpawnPos(Pos(8,91,8));game->level=game->overworldLevel=root;
    auto* server=new ServerSideNetworkHandler(game,game->raknetInstance);game->netCallback=server;
    assert(game->raknetInstance->host("brewing acceptance",std::atoi(argv[1]),4));server->levelGenerated(root);
    BrewingPeer client;assert(client.wire.connect("127.0.0.1",std::atoi(argv[1])));
    auto pump=[&] {game->raknetInstance->runEvents(server);client.wire.runEvents(&client);std::this_thread::sleep_for(std::chrono::milliseconds(3));};
    auto until=[&](std::function<bool()> done) {
        auto end=std::chrono::steady_clock::now()+std::chrono::seconds(15);
        while(!done()&&std::chrono::steady_clock::now()<end)pump();assert(done());
    };
    until([&] {return client.started&&client.inventory.nativeState.present&&!root->players.empty();});
    auto* player=dynamic_cast<ServerPlayer*>(root->players[0]);assert(player);
    auto submit=[&](SendInventoryPacket p,int status=NativeInventoryAction::Accepted) {
        const auto seq=p.action.sequence;client.wire.send(p);
        until([&] {return client.inventory.nativeState.acknowledged==seq;});
        assert(client.inventory.nativeState.status==status);
    };
    submit(client.request(NativeInventoryAction::Hotbar));assert(player->inventoryV1);
    for(int x=3;x<14;++x)for(int z=3;z<14;++z)for(int y=85;y<100;++y)root->setTileNoUpdate(x,y,z,0);
    root->setTile(7,90,7,Tile::stoneBrick->id);player->moveTo(9.5f,91,9.5f,0,0);
    player->inventory->clearInventory();
    ItemInstance standItem(379,1,0),water(373,1,0),wart(372,2,0),cream(378,1,0),bad(Item::emerald,2);
    player->inventory->setItem(9,&standItem);
    for(int s=10;s<13;++s)player->inventory->setItem(s,&water);
    player->inventory->setItem(13,&wart);player->inventory->setItem(14,&cream);player->inventory->setItem(15,&bad);
    auto revision=client.inventory.nativeState.revision;player->sendInventory();until([&] {return client.inventory.nativeState.revision>revision;});
    auto place=client.request(NativeInventoryAction::Use);place.action.slot=9;place.action.expectedId=379;
    place.action.x=7;place.action.y=90;place.action.z=7;place.action.face=1;submit(place);
    assert(root->getTile(7,91,7)==117&&count(player,379)==0);
    auto* stand=dynamic_cast<BrewingStandTileEntity*>(root->getTileEntity(7,91,7));assert(stand);
    auto open=client.request(NativeInventoryAction::Use);open.action.slot=-1;
    open.action.x=7;open.action.y=91;open.action.z=7;open.action.face=1;submit(open);
    until([&] {return client.openCount==1&&player->containerMenu!=NULL;});
    assert(dynamic_cast<BrewingStandMenu*>(player->containerMenu)&&client.containerId==player->containerMenu->containerId);
    auto transfer=[&](int source,int destination,int amount=1,bool fromStand=false,int status=NativeInventoryAction::Accepted) {
        auto p=client.request(NativeInventoryAction::Transfer);p.action.x=client.containerId;p.action.slot=source;p.action.slot2=destination;p.action.count=amount;p.action.flags=fromStand?1:0;
        submit(p,status);return p;
    };
    for(int s=0;s<3;++s)transfer(10+s,s);
    // Empty destination lets the generic transfer model succeed, exercising
    // brewing-specific validation BEFORE inventory commit (not stack mismatch).
    transfer(15,3,1,false,NativeInventoryAction::InvalidContext);
    assert(count(player,Item::emerald->id)==2&&stand->items[3].isNull());
    transfer(13,3,2);assert(count(player,373)==0&&count(player,372)==0);
    assert(client.mirror.getPotionBits()==7&&stand->getPotionBits()==7);
    auto* menu=dynamic_cast<BrewingStandMenu*>(player->containerMenu);
    stand->tick();menu->broadcastChanges();until([&] {return client.mirror.brewTime==400;});
    for(int t=0;t<400;++t)stand->tick();menu->broadcastChanges();
    until([&] {return client.mirror.items[0].getAuxValue()==16&&client.mirror.items[2].getAuxValue()==16&&client.mirror.items[3].count==1;});
    transfer(3,-1,1,true);transfer(14,3,1);
    stand->tick();for(int t=0;t<400;++t)stand->tick();menu->broadcastChanges();
    until([&] {return client.mirror.items[0].getAuxValue()==8195&&client.mirror.items[2].getAuxValue()==8195;});
    auto withdrawal=transfer(0,-1,1,true);assert(count(player,373,8195)==1&&stand->items[0].isNull());
    // Replay must not duplicate a potion or consume another bottle.
    client.wire.send(withdrawal);for(int t=0;t<40;++t)pump();
    assert(count(player,373,8195)==1&&stand->items[1].id==373);
    player->moveTo(100,91,100,0,0);
    transfer(1,-1,1,true,NativeInventoryAction::InvalidContext);
    assert(count(player,373,8195)==1&&stand->items[1].id==373);
    printf("PASS real socket native survival placement/open, four-slot transfer, three-bottle brewing/data replication, atomic bad-slot rejection, withdrawal/replay and range protection\n");
    game->saveNativeWorlds();game->closeNativeWorlds();return 0;
}
