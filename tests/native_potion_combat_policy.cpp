#include "network/RakNetInstance.h"
#include "world/level/Level.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/material/Material.h"
#include "world/level/tile/Tile.h"
#include "world/level/tile/entity/TileEntity.h"
#include "world/level/biome/Biome.h"
#include "world/entity/MobCategory.h"
#include "util/Mth.h"
#include "world/item/Item.h"
#include "world/item/alchemy/NativePotionEffects.h"
#include "world/item/alchemy/ThrownPotion.h"
#include "world/entity/player/Player.h"
#include "world/phys/HitResult.h"
#include <cassert>
#include <cstdio>
namespace MinecraftPEServer {bool gAppAlive=true;}
struct Armored:Player {Armored(Level*l):Player(l,false){}int getArmorValue(){return 20;}};
struct Splash:ThrownPotion {Splash(Level*l,Mob*o,int v):ThrownPotion(l,o,v){}using ThrownPotion::onHit;};
int main(){
 Mth::initMth();Material::initMaterials();MobCategory::initMobCategories();Tile::initTiles();Item::initItems();Biome::initBiomes();TileEntity::initTileEntities();
 Level* l=new Level(new MemoryLevelStorage(),"potion-policy",LevelSettings(73,GameType::Survival,LGV_ORIGINAL),0);
 RakNetInstance wire;l->raknetInstance=&wire;l->difficulty=2;
 auto*owner=new Player(l,false);owner->moveTo(30.5,75,30.5,0,0);l->addEntity(owner);
 auto*target=new Armored(l);target->moveTo(31.5,75,30.5,0,0);l->addEntity(target);
 target->health=20;target->potionEffects.add(target,NativePotionEffect(7,1,0));
 assert(target->health==14&&!target->bypassArmor);
 target->invulnerableTime=0;target->potionEffects.add(target,NativePotionEffect(19,25,0));target->potionEffects.tick(target);
 assert(target->health==13&&!target->bypassArmor);target->potionEffects.clear();
 target->abilities.invulnerable=true;target->invulnerableTime=0;
 target->potionEffects.add(target,NativePotionEffect(7,1,0));assert(target->health==13&&!target->bypassArmor);
 target->abilities.invulnerable=false;target->health=20;target->invulnerableTime=0;
 int harm=PotionBrewing::mix(PotionBrewing::mix(PotionBrewing::mix(0,372),382),376)|16384;
 auto effects=PotionBrewing::effects(harm);assert(effects.size()==1&&effects[0].id==7);
 l->adventureSettings.noPvP=true;
 Splash denied(l,owner,harm);denied.setPos(target->x,target->y,target->z);denied.onHit(HitResult(target));assert(target->health==20);
 // Benefits still work with PvP disabled.
 int regen=PotionBrewing::mix(PotionBrewing::mix(0,372),370)|16384;
 Splash benefit(l,owner,regen);benefit.setPos(target->x,target->y,target->z);benefit.onHit(HitResult(target));assert(target->potionEffects.has(10));target->potionEffects.clear();
 // Neither a disconnected/missing owner nor a direct hit can bypass policy.
 l->detachEntityForTransfer(owner);Splash absent(l,owner,harm);absent.setPos(target->x,target->y,target->z);absent.onHit(HitResult(target));assert(target->health==20);
 l->addEntity(owner);l->adventureSettings.noPvP=false;target->invulnerableTime=0;
 Splash permitted(l,owner,harm);permitted.setPos(target->x,target->y,target->z);permitted.onHit(HitResult(target));assert(target->health==14);
 puts("PASS magic bypasses physical armor; creative immunity and bypass flag retained; splash policy, benefits, owner loss and allowed damage");
}
