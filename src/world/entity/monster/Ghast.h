#ifndef NET_MINECRAFT_WORLD_ENTITY_MONSTER__Ghast_H__
#define NET_MINECRAFT_WORLD_ENTITY_MONSTER__Ghast_H__
#include "../FlyingMob.h"
class Ghast : public FlyingMob {
public:
    Ghast(Level*);
    int getMaxHealth() override { return 10; }
    int getEntityTypeId() const override { return 39; }
    int getCreatureBaseType() const override { return MobTypes::BaseEnemy; }
    void readAdditionalSaveData(CompoundTag*) override;
    void addAdditonalSaveData(CompoundTag*) override;
    void tick() override;
    bool canSpawn() override;
    int getMaxSpawnClusterSize() override { return 1; }
    bool isCharging() const { return entityData.getByte(16) != 0; }
    void syncCharge() { entityData.set(16, (SynchedEntityData::TypeChar)(charge > 10 ? 1 : 0)); }
    float getCharge(float partial) const { return oldCharge+(charge-oldCharge)*partial; }
protected:
    void updateAi() override;
    void dropDeathLoot() override;
    const char* getAmbientSound() override { return "mob.ghast.moan"; }
    std::string getHurtSound() override { return "mob.ghast.scream"; }
    std::string getDeathSound() override { return "mob.ghast.death"; }
    bool canReach(float,float,float,float);
    int floatDuration, targetId, retargetTime, charge;
    int oldCharge;
    float xTarget,yTarget,zTarget;
};
#endif
