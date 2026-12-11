#ifndef NET_MINECRAFT_WORLD_ENTITY_MONSTER__WitherSkeleton_H__
#define NET_MINECRAFT_WORLD_ENTITY_MONSTER__WitherSkeleton_H__

#include "Skeleton.h"

class Level;
class Entity;

// Nether fortress undead. Subclasses Skeleton so the undead potion-effect
// inversion in NativePotionEffects (dynamic_cast<Skeleton*>) applies, but
// fights in melee with a stone sword instead of firing arrows and does not burn in daylight.
class WitherSkeleton : public Skeleton
{
    typedef Skeleton super;
public:
    WitherSkeleton(Level* level);

    int getMaxHealth() override { return 20; }
    virtual int getEntityTypeId() const override;
    // Nether undead do not ignite in daylight.
    bool burnsInSunlight() override { return false; }
    // Wields a stone sword (vanilla behavior)
    ItemInstance* getCarriedItem() override;

protected:
    const char* getAmbientSound() override;
    std::string getHurtSound() override;
    std::string getDeathSound() override;

    void checkHurtTarget(Entity* target, float distance) override;
    void dropDeathLoot() override;

private:
    ItemInstance sword;
};

#endif
