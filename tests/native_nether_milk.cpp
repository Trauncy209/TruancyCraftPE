// Coordinator compiles/runs. Real items, inventory and ServerPlayer use timer.
#include "client/Minecraft.h"
#include "client/gamemode/SurvivalMode.h"
#include "server/ServerPlayer.h"
#include "network/RakNetInstance.h"
#include "network/packet/ContainerSetContentPacket.h"
#include "world/level/Level.h"
#include "world/level/chunk/ChunkSource.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/material/Material.h"
#include "world/level/tile/Tile.h"
#include "world/level/tile/entity/TileEntity.h"
#include "world/level/biome/Biome.h"
#include "world/entity/MobCategory.h"
#include "world/entity/animal/Cow.h"
#include "world/entity/player/Inventory.h"
#include "world/entity/item/ItemEntity.h"
#include "world/item/Item.h"
#include "world/item/ItemInstance.h"
#include "nbt/CompoundTag.h"
#include "util/Mth.h"
#include <cassert>
#include <cstdio>

namespace {
struct Wire : RakNetInstance {
    int snapshots=0;
    void send(const RakNet::RakNetGUID&,Packet& p) override {
        if(dynamic_cast<ContainerSetContentPacket*>(&p))++snapshots;
    }
    void send(Packet&) override {}
    void send(Packet* p) override {delete p;}
};
struct Game : Minecraft {};
struct JavaLevel : Level {
    JavaLevel():Level(new MemoryLevelStorage(),"milk-java",LevelSettings(13,GameType::Survival),LGV_ORIGINAL) {}
    bool isJavaServerLevel() const override {return true;}
};
struct Fixture {
    Game* game=new Game();
    Wire wire;
    Level* level;
    ServerPlayer* player;
    Cow* cow;
    explicit Fixture(Level* given=nullptr) {
        level=given?given:new Level(new MemoryLevelStorage(),"milk-native",LevelSettings(13,GameType::Survival),LGV_ORIGINAL);
        level->setUpdateLights(false);level->raknetInstance=&wire;
        game->level=level;game->raknetInstance=&wire;game->gameMode=new SurvivalMode(game);
        level->getChunkSource()->create(0,0);
        player=new ServerPlayer(game,level);player->inventoryV1=true;
        player->owner=RakNet::RakNetGUID(123);player->name="MilkProbe";
        level->addEntity(player);player->moveTo(2,70,2,0,0);
        cow=new Cow(level);level->addEntity(cow);cow->moveTo(3,70,2,0,0);
        reset();
    }
    void reset(int id=325,int amount=1) {
        player->inventory->clearInventory();
        player->abilities.instabuild=false;
        ItemInstance stack(id,amount,0);player->inventory->setItem(9,&stack);
        player->inventory->moveToSelectedSlot(9,false);
    }
    ItemInstance* held() {return player->inventory->getSelected();}
    int count(int id) {
        int total=0;
        for(int s=Inventory::MAX_SELECTION_SIZE;s<player->inventory->getContainerSize();++s) {
            auto* i=player->inventory->getItem(s);if(i&&i->id==id)total+=i->count;
        }
        return total;
    }
    int dropped(int id) {
        int total=0;for(auto* e:level->getAllEntities())if(auto* i=dynamic_cast<ItemEntity*>(e))if(i->item.id==id)total+=i->item.count;
        return total;
    }
    void full() {
        for(int s=10;s<player->inventory->getContainerSize();++s) {
            ItemInstance stone(1,64,0);player->inventory->setItem(s,&stone);
        }
    }
    void effect() {player->potionEffects.add(player,{19,1200,0});player->potionEffects.add(player,{1,1200,0});}
};
void acquisition() {
    Fixture f;
    assert(Item::milk&&Item::milk->id==335&&Item::items[335]==Item::milk);
    assert(Item::bucket_empty->id==325&&Item::bucket_water->id==326&&Item::bucket_lava->id==327);
    assert(f.cow->interact(f.player));assert(f.held()->id==335&&f.held()->count==1);
    const auto nonce=f.player->inventoryNonce;
    auto* menu=f.player->containerMenu;
    const int snapshots=f.wire.snapshots;
    f.player->tick(); // Existing fingerprint sync publishes entity-interaction changes.
    assert(f.wire.snapshots>snapshots&&f.player->inventoryNonce==nonce&&f.player->containerMenu==menu);
    f.reset(325,3);assert(f.cow->interact(f.player));
    assert(f.held()->id==325&&f.held()->count==2&&f.count(335)==1);
    f.reset(325,3);f.full();int drops=f.dropped(335);
    assert(f.cow->interact(f.player));assert(f.count(325)==2&&f.count(335)==0&&f.dropped(335)==drops+1);
    f.reset();f.full();assert(f.cow->interact(f.player));assert(f.held()->id==335&&f.count(335)==1);
    f.reset();f.player->abilities.instabuild=true;assert(f.cow->interact(f.player));
    assert(f.held()->id==325&&f.held()->count==1&&f.count(335)==0);
    f.reset();f.player->moveTo(40,70,2,0,0);assert(!f.cow->interact(f.player));assert(f.held()->id==325);
    f.player->moveTo(2,70,2,0,0);
    for(int id:{326,327}) {f.reset(id);f.cow->interact(f.player);assert(f.held()->id==id&&f.held()->count==1);}
}
void drinking() {
    Fixture f;f.reset(335);f.effect();
    assert(Item::milk->getUseDuration(f.held())==32);
    assert(Item::milk->getUseAnimation()==UseAnim::drink);
    const auto nonce=f.player->inventoryNonce;
    auto* menu=f.player->containerMenu;
    Item::milk->use(f.held(),f.level,f.player);
    for(int n=0;n<31;++n)f.player->tick();
    assert(f.held()->id==335&&f.player->potionEffects.has(19));
    f.player->tick();assert(f.held()->id==325&&f.held()->count==1);
    assert(f.player->potionEffects.entries().empty()&&f.wire.snapshots>0);
    assert(f.player->inventoryNonce==nonce); // Completion is not a session reset.
    assert(f.player->containerMenu==menu); // Nor a menu replacement.
    f.reset(335);f.effect();f.player->abilities.instabuild=true;
    ItemInstance use=*f.held();Item::milk->useTimeDepleted(&use,f.level,f.player);
    assert(use.id==335&&use.count==1&&f.player->potionEffects.entries().empty());
    f.reset(335,2);f.full();f.effect();use=*f.held();int drops=f.dropped(325);
    Item::milk->useTimeDepleted(&use,f.level,f.player);
    assert(use.id==335&&use.count==1&&f.dropped(325)==drops+1);
    f.reset(335);f.effect();use=*f.held();f.reset(325);
    Item::milk->useTimeDepleted(&use,f.level,f.player);
    assert(use.id==335&&f.player->potionEffects.has(19)&&f.held()->id==325);
    // A cancelled drink never cures or generates a bucket.
    f.reset(335);Item::milk->use(f.held(),f.level,f.player);f.player->stopUsingItem();
    assert(f.held()->id==335&&f.player->potionEffects.has(19));
}
void authorityAndPersistence() {
    Fixture f;f.reset();f.level->isClientSide=true;
    assert(f.cow->interact(f.player));assert(f.held()->id==325&&f.count(335)==0);
    f.reset(335);ItemInstance copy=*f.held();
    Item::milk->useTimeDepleted(&copy,f.level,f.player);assert(copy.id==335&&f.held()->id==335);
    f.level->isClientSide=false;f.effect();f.level->isClientSide=true;
    Item::milk->useTimeDepleted(&copy,f.level,f.player);assert(f.player->potionEffects.has(19));
    f.level->isClientSide=false;
    Fixture java(new JavaLevel());assert(!java.cow->interact(java.player));assert(java.held()->id==325);
    java.reset(335);copy=*java.held();Item::milk->use(&copy,java.level,java.player);
    Item::milk->useTimeDepleted(&copy,java.level,java.player);assert(copy.id==335&&java.held()->id==335);
    // Same vanilla ID/count/aux save path, including legacy overstacked data.
    ItemInstance original(335,2,0),restored;CompoundTag tag;original.save(&tag);restored.load(&tag);
    assert(ItemInstance::matches(&original,&restored));
    f.reset(335);copy=*f.held();Item::milk->useTimeDepleted(&copy,f.level,f.player);
    CompoundTag cured;f.player->potionEffects.save(&cured);
    f.effect();f.player->potionEffects.load(&cured);assert(f.player->potionEffects.entries().empty());
}
}
int main() {
    Mth::initMth();Material::initMaterials();MobCategory::initMobCategories();
    Tile::initTiles();Item::initItems();Biome::initBiomes();TileEntity::initTileEntities();
    acquisition();drinking();authorityAndPersistence();
    puts("PASS native milk acquisition, overflow, creative, 32-tick cure, authority and save regression");
}
