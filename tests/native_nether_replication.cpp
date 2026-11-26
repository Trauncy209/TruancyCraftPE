// Reference contracts: 4jcraft Fireball.cpp motion/owner reflection;
// Blaze.cpp entity-data flags, Ghast.cpp charge > 10, Slime.cpp size metadata.
// Independent authoritative and remote worlds; real wire serialization and ticks.
#include "network/RakNetInstance.h"
#include "network/packet/AddEntityPacket.h"
#include "network/packet/AddMobPacket.h"
#include "network/packet/SetEntityDataPacket.h"
#include "network/packet/NativeDimensionPacket.h"
#include "world/level/Level.h"
#include "world/level/LevelSettings.h"
#include "world/level/dimension/Dimension.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/material/Material.h"
#include "world/level/tile/Tile.h"
#include "world/level/biome/Biome.h"
#include "world/entity/MobCategory.h"
#include "world/entity/MobFactory.h"
#include "world/entity/monster/Blaze.h"
#include "world/entity/monster/Ghast.h"
#include "world/entity/monster/LavaSlime.h"
#include "world/entity/player/Player.h"
#include "world/item/Item.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>
#include <memory>

static void near(float a,float b) { assert(std::fabs(a-b)<0.00001f); }
static void decode(Packet& out,Packet& in) {
    RakNet::BitStream bytes; out.write(&bytes);
    RakNet::MessageID id; assert(bytes.Read(id)); in.read(&bytes);
}
struct Capture : IRakNetInstance {
    Fireball* remote=nullptr;
    int corrections=0;
    void send(Packet* p) override {
        std::unique_ptr<Packet> owner(p);
        if(auto* state=dynamic_cast<AddEntityPacket*>(p)) {
            assert(state->correction); ++corrections;
            state->nativeState=true;
            AddEntityPacket received;decode(*state,received);
            assert(received.valid && received.nativeState);
            if(remote) assert(received.applyProjectile(remote));
        }
    }
};
static Level* world(Capture& wire,bool remote) {
    auto* l=new Level(new MemoryLevelStorage(),"replication",LevelSettings(42L,GameType::Survival),LGV_ORIGINAL,Dimension::getNew(0));
    l->raknetInstance=&wire;l->setUpdateLights(false);l->difficulty=2;
    for(int cx=0;cx<4;++cx)for(int cz=0;cz<4;++cz)l->getChunk(cx,cz);
    for(int x=8;x<56;++x)for(int z=8;z<56;++z)for(int y=64;y<96;++y)l->setTileNoUpdate(x,y,z,0);
    l->isClientSide=remote;return l;
}
static std::unique_ptr<Mob> snapshot(Mob& source,Level* destination) {
    AddMobPacket outgoing(&source),received;decode(outgoing,received);
    std::unique_ptr<Mob> result(MobFactory::CreateMob(received.type,destination));
    assert(result && result->getEntityTypeId()==source.getEntityTypeId());
    result->getEntityData()->assignValues(&received.unpack);
    if(auto* s=dynamic_cast<Slime*>(result.get()))s->applySynchedSize();
    return result;
}
static void live(Mob& source,Mob& remote) {
    assert(source.getEntityData()->isDirty());
    SetEntityDataPacket outgoing(source.entityId,*source.getEntityData()),received;
    decode(outgoing,received);remote.getEntityData()->assignValues(&received.getUnpackedData());
    if(auto* s=dynamic_cast<Slime*>(&remote))s->applySynchedSize();
}
class ChargedGhast : public Ghast {
public: using Ghast::Ghast;
    void chargeAt(int n) {charge=n;syncCharge();}
};
int main() {
    setbuf(stdout,nullptr);Mth::initMth();Material::initMaterials();MobCategory::initMobCategories();Tile::initTiles();Item::initItems();Biome::initBiomes();
    Capture serverWire,clientWire;
    Level* server=world(serverWire,false);Level* client=world(clientWire,true);
    Blaze owner(server);owner.setPos(24,72,24);
    for(bool small:{false,true}) {
        Fireball authoritative(server,&owner,1,.2f,-.3f,small);
        authoritative.setPos(24,74,24);authoritative.xd=.21f;authoritative.yd=.04f;authoritative.zd=-.03f;
        Fireball remote(client,small);
        AddEntityPacket outgoing(&authoritative),received;
        // Legacy bytes are exactly the pre-extension AddEntity layout: ID,
        // entityId, byte type, xyz floats, aux int; no movement for aux=0.
        RakNet::BitStream legacy;outgoing.write(&legacy);assert(legacy.GetNumberOfBitsUsed()==22*8);
        decode(outgoing,received);assert(!received.nativeState && received.valid);
        outgoing.nativeState=true;AddEntityPacket state;decode(outgoing,state);
        assert(state.nativeState && state.ownerId==owner.entityId && state.small==small);
        assert(state.applyProjectile(&remote));near(remote.xPower,authoritative.xPower);
        near(remote.yPower,authoritative.yPower);near(remote.zPower,authoritative.zPower);
        serverWire.remote=&remote;
        for(int tick=0;tick<8;++tick) {
            // Tick remote first, then receive the authoritative correction.
            float x=remote.x,dx=remote.xd,power=remote.xPower;
            remote.tick();near(remote.x,x+dx);near(remote.xd,(dx+power)*.95f);
            authoritative.tick();assert(!authoritative.removed && !remote.removed);
            near(remote.x,authoritative.x);near(remote.y,authoritative.y);near(remote.z,authoritative.z);
            near(remote.xd,authoritative.xd);
        }
        if(!small) {
            Player reflector(server,false);reflector.yRot=90;reflector.xRot=-15;
            int n=serverWire.corrections;assert(authoritative.hurt(&reflector,1));
            assert(serverWire.corrections==n+1 && remote.ownerId==reflector.entityId);
            near(remote.xPower,authoritative.xPower);near(remote.yd,authoritative.yd);assert(remote.xd<0);
        } else assert(!authoritative.hurt(&owner,1));
        // Entry/reconnect uses a new independent instance, not a shared pointer.
        Fireball reconnect(client,small);AddEntityPacket snapshotPacket(&authoritative),snapshotRead;
        snapshotPacket.nativeState=true;decode(snapshotPacket,snapshotRead);assert(snapshotRead.applyProjectile(&reconnect));
        assert(reconnect.ownerId==authoritative.ownerId);near(reconnect.zPower,authoritative.zPower);
        outgoing.xPower=std::numeric_limits<float>::infinity();AddEntityPacket bad;decode(outgoing,bad);assert(!bad.valid);
        outgoing.xPower=authoritative.xPower;
        RakNet::BitStream truncated;outgoing.write(&truncated);
        RakNet::BitStream shortened(truncated.GetData(),truncated.GetNumberOfBytesUsed()-2,false);
        RakNet::MessageID id;assert(shortened.Read(id));AddEntityPacket incomplete;incomplete.read(&shortened);assert(!incomplete.valid);
        outgoing.small=!small;AddEntityPacket wrongSubtype;decode(outgoing,wrongSubtype);assert(!wrongSubtype.valid);
        AddEntityPacket empty;RakNet::BitStream noBytes;empty.read(&noBytes);assert(!empty.valid);
        serverWire.remote=nullptr;
    }
    puts("PASS Fireball native/legacy spawn, independent remote ticks, corrections, reflection, reconnect, malformed state");
    Blaze blaze(server);blaze.setCharged(false);auto b=snapshot(blaze,client);
    auto* remoteBlaze=dynamic_cast<Blaze*>(b.get());assert(remoteBlaze && !remoteBlaze->isCharged());
    blaze.setCharged(true);live(blaze,*b);assert(remoteBlaze->isCharged());
    auto br=snapshot(blaze,client);assert(dynamic_cast<Blaze*>(br.get())->isCharged());
    blaze.setCharged(false);live(blaze,*b);assert(!remoteBlaze->isCharged());
    ChargedGhast ghast(server);ghast.chargeAt(10);auto g=snapshot(ghast,client);
    auto* remoteGhast=dynamic_cast<Ghast*>(g.get());assert(remoteGhast && !remoteGhast->isCharging());
    ghast.chargeAt(15);live(ghast,*g);assert(remoteGhast->isCharging());
    auto gr=snapshot(ghast,client);assert(dynamic_cast<Ghast*>(gr.get())->isCharging());
    ghast.chargeAt(-40);live(ghast,*g);assert(!remoteGhast->isCharging());
    LavaSlime magma(server);magma.setSlimeSize(1);auto m=snapshot(magma,client);
    auto* remoteMagma=dynamic_cast<LavaSlime*>(m.get());assert(remoteMagma && remoteMagma->getSlimeSize()==1);
    remoteMagma->health=1;magma.setSlimeSize(4);live(magma,*m);
    assert(remoteMagma->getSlimeSize()==4 && remoteMagma->health==1);near(remoteMagma->bbWidth,2.4f);
    auto mr=snapshot(magma,client);auto* reconnectMagma=dynamic_cast<LavaSlime*>(mr.get());
    assert(reconnectMagma && reconnectMagma->getSlimeSize()==4);near(reconnectMagma->bbHeight,2.4f);
    magma.setSlimeSize(2);live(magma,*m);assert(remoteMagma->getSlimeSize()==2);near(remoteMagma->bbWidth,1.2f);
    RakNet::RakNetGUID peer;peer.g=1234567;assert(!NativeEntityReplication::enabled(peer));
    NativeEntityReplication::negotiate(peer,true);assert(NativeEntityReplication::enabled(peer));
    NativeEntityReplication::negotiate(peer,false);assert(!NativeEntityReplication::enabled(peer));
    puts("PASS actual SynchedEntityData AddMob entry/reconnect and dirty live Blaze/Ghast/Magma size/hitbox state; capability default-off/teardown");
    puts("PASS native Nether replication contracts");
}
