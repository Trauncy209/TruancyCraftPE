// Compiles against both the pre-fix tree and corrected tree. The optional
// protocol helpers allow running the same *behavioral assertions* on old code;
// they do not replace production serialization or weaken expected results.
#include "network/RakNetInstance.h"
#include "network/packet/AddEntityPacket.h"
#include "network/packet/AddMobPacket.h"
#include "world/entity/monster/Blaze.h"
#include "world/entity/projectile/Fireball.h"
#include "world/entity/monster/Ghast.h"
#include "world/entity/monster/LavaSlime.h"
#include "world/entity/MobFactory.h"
#include "world/entity/MobCategory.h"
#include "world/level/Level.h"
#include "world/level/LevelSettings.h"
#include "world/level/dimension/Dimension.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/material/Material.h"
#include "world/level/tile/Tile.h"
#include "world/level/biome/Biome.h"
#include "world/item/Item.h"
#include "nbt/CompoundTag.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>

// Old AddEntity has no native tail; use its unchanged generic reconstruction.
template<class P> static auto negotiate(P& p,int) -> decltype(p.nativeState=true,void()) {p.nativeState=true;}
template<class P> static void negotiate(P&,long) {}
template<class P> static auto apply(P& p,Fireball& f,int) -> decltype(p.applyProjectile(&f),void()) {assert(p.applyProjectile(&f));}
template<class P> static void apply(P& p,Fireball& f,long) {f.setPos(p.x,p.y,p.z);if(p.hasMovementData())f.lerpMotion(p.xd,p.yd,p.zd);}
struct Wire : IRakNetInstance { void send(Packet* p) override {delete p;} };
static Level* world(Wire& wire,bool remote) {
    auto*l=new Level(new MemoryLevelStorage(),"replication-reference",LevelSettings(42L,GameType::Survival),LGV_ORIGINAL,Dimension::getNew(0));
    l->raknetInstance=&wire;l->setUpdateLights(false);l->difficulty=2;
    for(int cx=0;cx<4;++cx)for(int cz=0;cz<4;++cz)l->getChunk(cx,cz);
    for(int x=16;x<40;++x)for(int z=16;z<40;++z)for(int y=68;y<84;++y)l->setTileNoUpdate(x,y,z,0);
    l->isClientSide=remote;return l;
}
static std::unique_ptr<Mob> snapshot(Mob& source,Level* destination) {
    AddMobPacket out(&source),in;RakNet::BitStream bytes;out.write(&bytes);RakNet::MessageID id;assert(bytes.Read(id));in.read(&bytes);
    std::unique_ptr<Mob> result(MobFactory::CreateMob(in.type,destination));assert(result);
    // Force a conflicting independent remote constructor size, never rely on
    // chance to reveal the original random-size snapshot defect.
    if(auto* slime=dynamic_cast<Slime*>(result.get()))slime->setSlimeSize(1);
    result->getEntityData()->assignValues(&in.unpack);return result;
}
int main(int argc,char**argv) {
    assert(argc==2);setbuf(stdout,nullptr);Mth::initMth();Material::initMaterials();MobCategory::initMobCategories();Tile::initTiles();Item::initItems();Biome::initBiomes();
    Wire wire;Level* server=world(wire,false);Level* client=world(wire,true);
    if(!strcmp(argv[1],"F02")) {
        Blaze owner(server);owner.setPos(24,74,24);
        Fireball authoritative(server,&owner,1,.2f,0,false),remote(client,false);
        authoritative.setPos(24,74,24);authoritative.xd=.2f;authoritative.yd=.04f;
        AddEntityPacket out(&authoritative),in;negotiate(out,0);RakNet::BitStream bytes;out.write(&bytes);RakNet::MessageID id;assert(bytes.Read(id));in.read(&bytes);apply(in,remote,0);
        // Source reference accelerates on client as on server and retains owner.
        authoritative.tick();remote.tick();
        assert(std::fabs(authoritative.x-remote.x)<.00001f);
        assert(std::fabs(authoritative.xd-remote.xd)<.00001f);
        assert(std::fabs(authoritative.xPower-remote.xPower)<.00001f);
        assert(authoritative.ownerId==remote.ownerId);
        puts("PASS F02 independent wire-spawn and client/server tick equality");
    } else {
        assert(!strcmp(argv[1],"F03") || !strcmp(argv[1],"F03-ghast") || !strcmp(argv[1],"F03-size"));
        if(!strcmp(argv[1],"F03")) {
        Blaze blaze(server);blaze.setCharged(true);auto b=snapshot(blaze,client);auto* rb=dynamic_cast<Blaze*>(b.get());assert(rb);
        assert(rb->isCharged());
        }
        if(strcmp(argv[1],"F03-size")) {
        Ghast ghast(server);CompoundTag tag;tag.putInt("Charge",15);ghast.readAdditionalSaveData(&tag);
        auto g=snapshot(ghast,client);auto* rg=dynamic_cast<Ghast*>(g.get());assert(rg && rg->isCharging());
        }
        if(strcmp(argv[1],"F03-ghast")) {
        LavaSlime magma(server);magma.setSlimeSize(4);auto m=snapshot(magma,client);auto* rm=dynamic_cast<LavaSlime*>(m.get());assert(rm);
        // Real remote tick consumes received size metadata and updates hitbox.
        rm->setPos(24,74,24);rm->tick();assert(rm->getSlimeSize()==4);assert(std::fabs(rm->bbWidth-2.4f)<.00001f);
        }
        puts("PASS F03 independent charged/size snapshot reconstruction and remote tick");
    }
}
