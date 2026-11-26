#ifndef TCPE_FIREBALL_H
#define TCPE_FIREBALL_H
#include "../Entity.h"
class Mob;
// Native adaptation of 4J AbstractHurtingProjectile/Fireball/SmallFireball.
class Fireball : public Entity {
public:
    Fireball(Level* level, bool small = false);
    Fireball(Level* level, Mob* owner, float dx, float dy, float dz, bool small = false);
    void tick() override;
    bool hurt(Entity* source, int damage) override;
    bool isPickable() override { return !small; }
    int getEntityTypeId() const override { return small ? 86 : 85; }
    void readAdditionalSaveData(CompoundTag*) override;
    void addAdditonalSaveData(CompoundTag*) override;
    void syncNativeState();
    int ownerId;
    bool small;
    float xPower, yPower, zPower;
private:
    int life;
};
#endif
