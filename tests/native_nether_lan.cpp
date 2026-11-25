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
#include "world/level/tile/Tile.h"
#include "world/level/tile/entity/TileEntity.h"
#include "world/level/biome/Biome.h"
#include "world/entity/MobCategory.h"
#include "world/entity/player/Inventory.h"
#include "world/item/Item.h"
#include "world/level/portal/PortalForcer.h"
#include "raknet/RakPeerInterface.h"
#include <cassert>
#include <chrono>
#include <thread>
#include <functional>
#include <iostream>
#include <algorithm>
#include <sys/stat.h>
#include <fstream>
#include <unistd.h>

struct Game : Minecraft {};
struct LegacyLogin : LoginPacket {
    LegacyLogin(const char* name) : LoginPacket(name, SharedConstants::NetworkProtocolVersion) {}
    void write(RakNet::BitStream* s) override {
        s->Write((RakNet::MessageID)(ID_USER_PACKET_ENUM+PACKET_LOGIN));
        s->Write(clientName); s->Write(clientNetworkVersion); s->Write(clientNetworkLowestSupportedVersion);
    }
};
struct Client : NetEventCallback {
    RakNetInstance wire;
    std::string name;
    RakNet::RakNetGUID server;
    bool legacy, started=false;
    unsigned epoch=0;
    int dimension=0, entityId=0, changes=0, blocks=0, mobs=0, inventories=0, removed=0;
    float x=0,y=0,z=0;
    bool holdAck=false;
    NativeDimensionPacket lastChange;
    NativeInventorySnapshot inventoryState;
    int messages=0;
    explicit Client(const char* name,bool legacy=false) : name(name),legacy(legacy) {}
    void onConnect(const RakNet::RakNetGUID& id) override {
        server=id;
        if(legacy){LegacyLogin login(name.c_str());wire.send(login);}
        else {LoginPacket login(name.c_str(),SharedConstants::NetworkProtocolVersion);wire.send(login);}
    }
    void handle(const RakNet::RakNetGUID&,LoginStatusPacket* p) override {assert(p->status==0);wire.setIsLoggedIn(true);}
    NetEventCallback* routePacket(const RakNet::RakNetGUID& source,bool framed,int dim,unsigned generation,int type) override {
        if(source!=server)return NULL;
        if(type==PACKET_NATIVE_DIMENSION)return !framed&&epoch?this:NULL;
        return epoch ? (framed&&dim==dimension&&generation==epoch?this:NULL) : (!framed?this:NULL);
    }
    void handle(const RakNet::RakNetGUID&,StartGamePacket* p) override {
        epoch=p->nativeEpoch;dimension=p->nativeDimension;entityId=p->entityId;
        x=p->x;y=p->y;z=p->z;started=true;
        wire.setNativeFrameState(dimension,epoch);
        ReadyPacket ready(ReadyPacket::READY_CLIENTGENERATION);wire.send(ready);
    }
    void acknowledge() {NativeDimensionPacket ack=lastChange;ack.acknowledgement=true;wire.send(ack);}
    void handle(const RakNet::RakNetGUID&,NativeDimensionPacket* p) override {
        assert(p->valid&&!p->acknowledgement&&p->epoch==epoch+1);
        lastChange=*p;epoch=p->epoch;dimension=p->dimension;x=p->x;y=p->y;z=p->z;++changes;
        wire.setNativeFrameState(dimension,epoch);
        if(!holdAck)acknowledge();
    }
    void handle(const RakNet::RakNetGUID&,UpdateBlockPacket*) override {++blocks;}
    void handle(const RakNet::RakNetGUID&,AddMobPacket*) override {++mobs;}
    void handle(const RakNet::RakNetGUID&,ContainerSetContentPacket* packet) override {++inventories;inventoryState=packet->nativeState;}
    void handle(const RakNet::RakNetGUID&,RemovePlayerPacket*) override {++removed;}
    void handle(const RakNet::RakNetGUID&,MessagePacket*) override {++messages;}
};
static Player* named(Level* world,const char* name){for(Player* p:world->players)if(p->name==name)return p;return NULL;}
static int itemCount(Player* p,int id){int count=0;for(int i=Inventory::MAX_SELECTION_SIZE;i<p->inventory->getContainerSize();++i){auto* item=p->inventory->getItem(i);if(item&&item->id==id)count+=item->count;}return count;}
int main(int argc,char** argv) {
    assert(argc==2||argc==3);setbuf(stdout,NULL);
    Mth::initMth();Material::initMaterials();MobCategory::initMobCategories();Tile::initTiles();Item::initItems();Biome::initBiomes();
    TileEntity::initTileEntities();
    mkdir("world",0700);
    Game* game=new Game();
    delete game->raknetInstance;
    game->raknetInstance=new RakNetInstance();
    game->gameMode=new SurvivalMode(game);
    auto* root=new ServerLevel(new ExternalFileLevelStorage("world","world"),"LAN fixture",LevelSettings(12345,GameType::Survival),LGV_ORIGINAL,Dimension::getNew(0));
    root->setUpdateLights(false);root->setSpawnPos(Pos(128,70,128));
    game->level=game->overworldLevel=root;
    auto* server=new ServerSideNetworkHandler(game,game->raknetInstance);game->netCallback=server;
    const int port=std::atoi(argv[1]);assert(game->raknetInstance->host("Nether LAN acceptance",port,8));server->levelGenerated(root);
    if (argc==3&&std::string(argv[2])=="serve") {
        std::ofstream("host-ready")<<"ready\n";
        auto end=std::chrono::steady_clock::now()+std::chrono::seconds(900);
        while(access("host-stop",F_OK)!=0&&std::chrono::steady_clock::now()<end) {
            game->raknetInstance->runEvents(server);
            Player* player=named(root,"LANSceneTest");
            if(!player&&game->netherLevel)player=named(game->netherLevel,"LANSceneTest");
            if(player)for(auto request:{std::make_pair("request-nether",-1),std::make_pair("request-overworld",0)})
                if(access(request.first,F_OK)==0) {server->queueDimension(player,request.second);unlink(request.first);}
            server->processDimensionTransfers();
            std::this_thread::sleep_for(std::chrono::milliseconds(3));
        }
        game->saveNativeWorlds();game->closeNativeWorlds();
        std::cout<<"PASS graphical-client host saved and shut down\n";return 0;
    }
    Client a("NetherAlice"),b("NetherBob"),legacy("LegacyCarol",true);
    assert(a.wire.connect("127.0.0.1",port)&&b.wire.connect("127.0.0.1",port)&&legacy.wire.connect("127.0.0.1",port));
    auto pump=[&]{game->raknetInstance->runEvents(server);a.wire.runEvents(&a);b.wire.runEvents(&b);legacy.wire.runEvents(&legacy);std::this_thread::sleep_for(std::chrono::milliseconds(3));};
    auto until=[&](std::function<bool()> done){auto end=std::chrono::steady_clock::now()+std::chrono::seconds(15);while(!done()&&std::chrono::steady_clock::now()<end)pump();assert(done());};
    auto settle=[&]{for(int i=0;i<50;++i)pump();};
    until([&]{return a.started&&b.started&&legacy.started&&root->players.size()==3&&a.inventories&&b.inventories&&legacy.inventories;});
    assert(a.epoch==1&&b.epoch==1&&legacy.epoch==0);
    Player* alice=named(root,"NetherAlice");Player* bob=named(root,"NetherBob");Player* carol=named(root,"LegacyCarol");assert(alice&&bob&&carol);
    ItemInstance rods(Item::blazeRod->id,7,0);alice->inventory->add(&rods);alice->health=13;
    const uint64_t initialNonce=static_cast<ServerPlayer*>(alice)->inventoryNonce;
    std::cout<<"PASS real three-peer login: negotiated and legacy clients\n";
    server->queueDimension(alice,-1);server->processDimensionTransfers();
    until([&]{return a.dimension==-1&&a.inventories>=2;});settle();
    Level* nether=game->netherLevel;assert(nether&&alice->level==nether&&alice->dimension==-1);
    assert(root->players.size()==2&&nether->players.size()==1&&bob->level==root&&carol->level==root);
    assert(alice->health==13&&itemCount(alice,Item::blazeRod->id)==7&&!alice->removed&&alice->inChunk);
    auto* sp=static_cast<ServerPlayer*>(alice);
    assert(sp->inventoryNonce!=initialNonce&&a.inventoryState.nonce==sp->inventoryNonce&&sp->inventoryAcknowledged==0);
    SendInventoryPacket action(alice,false);
    action.action.present=true;action.action.type=NativeInventoryAction::Hotbar;
    action.action.nonce=sp->inventoryNonce;action.action.sequence=1;action.action.baseRevision=sp->inventoryRevision;
    a.wire.send(action);settle();
    assert(sp->inventoryAcknowledged==1&&sp->inventoryStatus==NativeInventoryAction::Accepted);
    std::cout<<"PASS transfer renews inventory nonce; first fresh transaction accepted without a stranded sequence gap\n";
    assert(root->getEntity(alice->entityId)==NULL&&nether->getEntity(alice->entityId)==alice);
    assert(a.changes==1&&b.changes==0&&legacy.changes==0);
    std::cout<<"PASS per-player transfer keeps unrelated/legacy peers in Overworld; inventory/health/ownership retained\n";
    int ab=a.blocks,bb=b.blocks,cb=legacy.blocks;
    root->setTileAndData(40,110,40,1,0);settle();
    assert(a.blocks==ab&&b.blocks==bb+1&&legacy.blocks==cb+1);
    ab=a.blocks;bb=b.blocks;cb=legacy.blocks;
    nether->setTileAndData(40,110,40,1,0);settle();
    assert(a.blocks==ab+1&&b.blocks==bb&&legacy.blocks==cb);
    std::cout<<"PASS real-wire block broadcasts isolated in both directions\n";
    int am=a.messages,bm=b.messages,cm=legacy.messages;
    server->displayGameMessage("Private fixture cross-dimension chat");settle();
    assert(a.messages==am+1&&b.messages==bm+1&&legacy.messages==cm+1);
    std::cout<<"PASS chat remains network-wide while gameplay packets stay dimension-scoped\n";
    float oldX=alice->x;
    a.wire.setNativeFrameState(0,1);MovePlayerPacket stale(alice->entityId,211,100,211,0,0);a.wire.send(stale);settle();assert(alice->x==oldX);
    a.wire.setNativeFrameState(-1,a.epoch);a.wire.send(stale);settle();assert(alice->x==211);
    a.wire.setNativeFrameState(0,a.epoch);MovePlayerPacket wrong(alice->entityId,212,100,212,0,0);a.wire.send(wrong);settle();assert(alice->x==211);
    a.wire.setNativeFrameState(-1,a.epoch);
    assert(!server->routePacket(a.wire.getPeer()->GetMyGUID(),false,0,0,PACKET_MOVEPLAYER));
    std::cout<<"PASS stale epoch, wrong dimension and unframed input rejected; current framed input accepted\n";
    a.holdAck=true;int beforeInventory=a.inventories;
    server->queueDimension(alice,0);server->processDimensionTransfers();until([&]{return a.dimension==0;});settle();
    assert(a.inventories==beforeInventory);float barrierX=alice->x;
    MovePlayerPacket premature(alice->entityId,200,100,200,0,0);a.wire.send(premature);settle();assert(alice->x==barrierX);
    a.acknowledge();until([&]{return a.inventories>beforeInventory;});a.holdAck=false;
    assert(root->players.size()==3&&nether->players.empty());
    std::cout<<"PASS transition acknowledgement barrier suspends gameplay and releases authoritative snapshot\n";
    server->queueDimension(carol,-1);server->processDimensionTransfers();settle();assert(carol->level==root&&legacy.changes==0);
    server->queueDimension(alice,-1);server->processDimensionTransfers();until([&]{return a.dimension==-1&&a.changes==3;});settle();
    assert(nether->saveNetworkPlayer(alice));
    a.wire.disconnect();until([&]{return named(nether,"NetherAlice")==NULL;});
    a.started=false;a.epoch=0;a.dimension=0;a.wire.setNativeFrameState(0,0);int before=a.inventories;
    assert(a.wire.connect("127.0.0.1",port));until([&]{return a.started&&a.inventories>before&&named(nether,"NetherAlice");});
    alice=named(nether,"NetherAlice");assert(a.dimension==-1&&alice->health==13&&itemCount(alice,Item::blazeRod->id)==7);
    assert(!named(root,"NetherAlice")&&root->players.size()==2);
    std::cout<<"PASS actual disconnect/reconnect restores Nether from shared durable player record\n";
    // An acknowledgement for another peer or generation cannot unlock this one.
    assert(!server->routePacket(b.wire.getPeer()->GetMyGUID(),true,-1,a.epoch,PACKET_NATIVE_DIMENSION));
    assert(std::count(nether->players.begin(),nether->players.end(),alice)==1);
    // Drive actual server Player/Tile portal contact, not a direct queued request.
    Vec3 portalExit;
    assert(PortalForcer::prepare(nether,alice->x,alice->y-alice->heightOffset,alice->z,portalExit));
    Pos portal(-1,-1,-1);
    for(int x=int(portalExit.x)-3;x<=int(portalExit.x)+3;++x)
        for(int z=int(portalExit.z)-3;z<=int(portalExit.z)+3;++z)
            for(int y=int(portalExit.y)-1;y<=int(portalExit.y)+2;++y)
                if(nether->getTile(x,y,z)==Tile::portalTile->id)portal=Pos(x,y,z);
    assert(portal.y>=0);alice->changingDimensionDelay=0;
    const int priorChanges=a.changes;
    for(int i=0;i<90&&alice->level==nether;++i) {
        alice->moveTo(portal.x+.5f,portal.y,portal.z+.5f,0,0);
        nether->tickEntities();server->processDimensionTransfers();
    }
    until([&]{return a.changes>priorChanges&&a.dimension==0;});settle();
    assert(alice->level==root&&bob->level==root&&carol->level==root);
    std::cout<<"PASS ordinary server portal occupancy/timer queues real-wire return without global world switch\n";
    server->queueDimension(alice,-1);server->processDimensionTransfers();until([&]{return a.dimension==-1;});settle();
    root->getLevelData()->setKeepInventory(true);nether->getLevelData()->setKeepInventory(true);
    alice->hurt(NULL,1000);assert(alice->health<=0);
    RespawnPacket respawn(alice);a.wire.send(respawn);
    until([&]{game->raknetInstance->runEvents(server);server->processDimensionTransfers();return alice->level==root;});
    until([&]{return a.dimension==0;});settle();
    assert(alice->level==root&&alice->health==20&&itemCount(alice,Item::blazeRod->id)==7);
    assert(root->getCubes(alice,alice->bb).empty());
    std::cout<<"PASS native client death request returns Nether player to Overworld with keepInventory\n";
    game->saveNativeWorlds();
    a.wire.disconnect();b.wire.disconnect();legacy.wire.disconnect();settle();
    game->closeNativeWorlds();
    std::cout<<"PASS all peers disconnect, both dimensions save and teardown safely\n";
    // Intentionally retain the harness Game: it owns a platform-less test context.
}
