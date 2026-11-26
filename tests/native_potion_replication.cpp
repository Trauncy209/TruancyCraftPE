#include "network/RakNetInstance.h"
#include "network/packet/AddEntityPacket.h"
#include "network/packet/AddMobPacket.h"
#include "network/packet/SetEntityDataPacket.h"
#include "world/level/Level.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/material/Material.h"
#include "world/level/tile/Tile.h"
#include "world/level/biome/Biome.h"
#include "world/level/tile/entity/TileEntity.h"
#include "world/entity/MobCategory.h"
#include "world/entity/player/Player.h"
#include "world/item/Item.h"
#include "world/item/alchemy/ThrownPotion.h"
#include "nbt/CompoundTag.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>
static bool effects(const SynchedEntityData::DataList& values){for(auto* v:values)if(v->getId()==SynchedEntityData::DATA_NATIVE_POTIONS)return true;return false;}
static void readPacket(Packet& out,Packet& in){RakNet::BitStream stream;out.write(&stream);unsigned char id=0;assert(stream.Read(id));in.read(&stream);}
int main(){
 setbuf(stdout,NULL);Mth::initMth();Material::initMaterials();MobCategory::initMobCategories();Tile::initTiles();Item::initItems();Biome::initBiomes();TileEntity::initTileEntities();
 auto* level=new Level(new MemoryLevelStorage(),"potion-wire",LevelSettings(19,GameType::Survival),LGV_ORIGINAL);
 auto* owner=new Player(level,false);owner->name="PotionOwner";owner->moveTo(32.5,80,32.5,0,0);level->addEntity(owner);
 ThrownPotion shot(level,owner,0x600c);shot.setPos(32.5,82,34.5);shot.xd=.123456f;shot.yd=.234567f;shot.zd=-.345678f;
 AddEntityPacket spawn(&shot,shot.potion);spawn.nativeState=true;AddEntityPacket decoded;readPacket(spawn,decoded);
 assert(decoded.valid&&decoded.nativeState&&decoded.type==87&&decoded.ownerId==owner->entityId&&decoded.data()==shot.potion);
 ThrownPotion mirror(level);mirror.potion=shot.potion;assert(decoded.applyProjectile(&mirror));
 assert(mirror.getNativeOwnerId()==owner->entityId&&mirror.x==shot.x&&mirror.xd==shot.xd&&mirror.yd==shot.yd&&mirror.zd==shot.zd);
 spawn.nativeState=false;AddEntityPacket legacy;readPacket(spawn,legacy);assert(legacy.valid&&!legacy.nativeState&&legacy.type==87&&legacy.data()==shot.potion);
 spawn.nativeState=true;spawn.ownerId=-1;AddEntityPacket negativeOwner;readPacket(spawn,negativeOwner);assert(!negativeOwner.valid);
 spawn.ownerId=owner->entityId;spawn.xd=std::numeric_limits<float>::quiet_NaN();AddEntityPacket nan;readPacket(spawn,nan);assert(!nan.valid);
 spawn.xd=shot.xd;spawn.ownerId=shot.entityId;AddEntityPacket selfOwner;readPacket(spawn,selfOwner);assert(!selfOwner.valid);
 AddEntityPacket bad(&shot,0x6100);bad.nativeState=true;AddEntityPacket badMeta;readPacket(bad,badMeta);assert(!badMeta.valid);
 spawn.ownerId=owner->entityId;RakNet::BitStream complete;spawn.write(&complete);RakNet::BitStream truncated(complete.GetData(),complete.GetNumberOfBytesUsed()-1,false);unsigned char id;truncated.Read(id);AddEntityPacket shortPacket;shortPacket.read(&truncated);assert(!shortPacket.valid);
 CompoundTag saved;shot.addAdditonalSaveData(&saved);ThrownPotion reopened(level);reopened.readAdditionalSaveData(&saved);assert(reopened.potion==shot.potion&&reopened.getNativeOwnerId()==owner->entityId);
 owner->potionEffects.add(owner,{12,1200,0});owner->syncNativePotionEffects();
 AddMobPacket mob(owner),oldMob,newMob;mob.nativePotions=false;readPacket(mob,oldMob);assert(!effects(oldMob.unpack));mob.nativePotions=true;readPacket(mob,newMob);assert(effects(newMob.unpack));
 SynchedEntityData data;data.define(SynchedEntityData::DATA_NATIVE_POTIONS,std::string());data.set(SynchedEntityData::DATA_NATIVE_POTIONS,SynchedEntityData::encodeNativePotions(owner->potionEffects));
 SetEntityDataPacket update(owner->entityId,data),oldUpdate,newUpdate;update.nativePotions=false;readPacket(update,oldUpdate);assert(!effects(oldUpdate.getUnpackedData()));update.nativePotions=true;readPacket(update,newUpdate);assert(effects(newUpdate.getUnpackedData()));
 puts("PASS negotiated potion owner/exact motion, legacy bytes, malformed bounds, owner-name persistence, per-recipient spawn/update effect filtering");
}
