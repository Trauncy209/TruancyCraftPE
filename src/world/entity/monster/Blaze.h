#ifndef NET_MINECRAFT_WORLD_ENTITY_MONSTER__Blaze_H__
#define NET_MINECRAFT_WORLD_ENTITY_MONSTER__Blaze_H__
#include "Monster.h"
#include "NetherTarget.h"
class Blaze : public Monster {
public:
    Blaze(Level* level);
    int getMaxHealth() override { return 20; }
    int getEntityTypeId() const override { return 37; }
    void readAdditionalSaveData(CompoundTag*) override;
    void addAdditonalSaveData(CompoundTag*) override;
    void aiStep() override;
    void die(Entity* source) override;
    bool isOnFire() override { return isCharged(); }
    bool canSpawn() override;
    bool isCharged() { return entityData.getByte(16) != 0; }
    void setCharged(bool value) { entityData.set(16, (SynchedEntityData::TypeChar)(value ? 1 : 0)); }
protected:
    Entity* findAttackTarget() override { Player* p=nearestNetherTarget(this,30);return p && canSee(p)?p:nullptr; }
    void checkHurtTarget(Entity*,float) override;
    void causeFallDamage(float) override {}
    bool isDarkEnoughToSpawn() override { return true; }
    void dropDeathLoot() override;
    const char* getAmbientSound() override { return "mob.blaze.breathe"; }
    std::string getHurtSound() override { return "mob.blaze.hit"; }
    std::string getDeathSound() override { return "mob.blaze.death"; }
    float allowedHeightOffset;
    int nextHeightOffsetChangeTick, attackCounter;
    bool playerKill;
};
#endif
