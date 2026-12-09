#ifndef NET_MINECRAFT_WORLD_ENTITY_MONSTER__Wither_H__
#define NET_MINECRAFT_WORLD_ENTITY_MONSTER__Wither_H__

#include "../FlyingMob.h"

class Level;
class Entity;
class Player;
class CompoundTag;

// Wither boss: 3-head flying mob, fires wither skulls, spawns with explosion.
class Wither : public FlyingMob
{
    typedef FlyingMob super;
public:
    Wither(Level* level);

    int getMaxHealth() override { return 300; }
    int getEntityTypeId() const override { return MobTypes::Wither; }
    int getCreatureBaseType() const override { return MobTypes::BaseEnemy; }

    void tick() override;
    void readAdditionalSaveData(CompoundTag*) override;
    void addAdditonalSaveData(CompoundTag*) override;

    bool isCharging() const { return charge > 0; }
    float getCharge(float partial) const { return oldCharge + (charge - oldCharge) * partial; }

protected:
    void updateAi() override;
    void dropDeathLoot() override;
    const char* getAmbientSound() override { return "mob.wither.idle"; }
    std::string getHurtSound() override { return "mob.wither.hurt"; }
    std::string getDeathSound() override { return "mob.wither.death"; }

    int charge, oldCharge, targetId, retargetTime;
    float xTarget, yTarget, zTarget;
};

#endif