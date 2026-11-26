#include "ThrownPotion.h"
#include "PotionBrewing.h"
#include "NativePotionEffects.h"
#include "../../entity/Mob.h"
#include "../../entity/player/Player.h"
#include "../../entity/monster/Zombie.h"
#include "../../entity/monster/Skeleton.h"
#include "../../level/Level.h"
#include "../../../network/RakNetInstance.h"
#include "../../../network/packet/AddEntityPacket.h"
#include "../../phys/HitResult.h"
#include "../../../nbt/CompoundTag.h"
#include <cmath>
ThrownPotion::ThrownPotion(Level* l):Throwable(l),potion(0) {entityRendererId=ER_THROWNEGG_RENDERER;}
void ThrownPotion::tick() {
    resolveNativeOwner();
    Throwable::tick();
    if(!removed&&level&&!level->isClientSide&&!level->isJavaServerLevel()&&level->raknetInstance){
        AddEntityPacket update(this,potion);update.correction=true;level->raknetInstance->send(update);
    }
}
ThrownPotion::ThrownPotion(Level* l,Mob* m,int p):Throwable(l,m),potion(p) {
    if(m&&m->isPlayer())nativeOwnerName=static_cast<Player*>(m)->name;
    entityRendererId=ER_THROWNEGG_RENDERER;
    // Base constructor dispatch cannot call our throw-power override.
    const float yaw=m->yRot*3.14159265358979323846f/180.f;
    const float pitch=m->xRot*3.14159265358979323846f/180.f;
    shoot(-std::sin(yaw)*std::cos(pitch),-std::sin(pitch-20.f*3.14159265358979323846f/180.f),std::cos(yaw)*std::cos(pitch),.5f,1);
}
void ThrownPotion::onHit(const HitResult& hit) {
    if(level->isClientSide||level->isJavaServerLevel())return;
    resolveNativeOwner();
    const std::vector<NativePotionEffect> effects=PotionBrewing::effects(potion);
    EntityList nearby=level->getEntities(this,bb.grow(4,2,4));
    for(size_t i=0;i<nearby.size();++i) {
        Mob* mob=dynamic_cast<Mob*>(nearby[i]);if(!mob)continue;
        const float d=distanceToSqr(mob);if(d>=16)continue;
        const double scale=(hit.type==ENTITY&&hit.entity==mob)?1.0:1.0-std::sqrt(d)/4.0;
        for(size_t j=0;j<effects.size();++j) {
            Entity* owner=level->getEntity(ownerId);
            const bool undead=dynamic_cast<Zombie*>(mob)||dynamic_cast<Skeleton*>(mob);
            const int effect=effects[j].id;
            const bool harmful=effect==2||effect==18||effect==19||
                (effect==7&&!undead)||(effect==6&&undead);
            // Retain native combat policy even if a thrower's entity has since
            // disconnected or changed dimensions; a missing owner is not a PvP bypass.
            if(harmful&&mob->isPlayer()&&mob!=owner&&level->adventureSettings.noPvP)continue;
            if(harmful&&(!owner||owner->isPlayer())&&!mob->isPlayer()&&level->adventureSettings.noPvM)continue;
            if(harmful&&(!owner||!owner->isPlayer())&&mob->isPlayer()&&level->adventureSettings.noMvP)continue;
            if(effects[j].id!=6&&effects[j].id!=7&&int(effects[j].duration*scale+.5)<=20)continue;
            mob->potionEffects.add(mob,effects[j],scale);
        }
    }
    level->playSound(x,y,z,"random.glass",1,1);remove();
}
void ThrownPotion::resolveNativeOwner() {
    if(!level||ownerId||nativeOwnerName.empty())return;
    for(auto* player:level->players)if(player&&player->name==nativeOwnerName){ownerId=player->entityId;break;}
}
void ThrownPotion::addAdditonalSaveData(CompoundTag* t) {
    Throwable::addAdditonalSaveData(t);t->putInt("Potion",potion);
    if(!nativeOwnerName.empty())t->putString("NativePotionOwner",nativeOwnerName);
}
void ThrownPotion::readAdditionalSaveData(CompoundTag* t) {
    Throwable::readAdditionalSaveData(t);potion=t->getInt("Potion")&0x60ff;
    ownerId=0;nativeOwnerName=t->getString("NativePotionOwner");
    if(nativeOwnerName.size()>64)nativeOwnerName.clear();
    resolveNativeOwner();
}
