#ifndef TCPE_NATIVE_POTION_EFFECTS_H
#define TCPE_NATIVE_POTION_EFFECTS_H
#include "PotionBrewing.h"
class Mob;
class CompoundTag;
// Owned by each Mob; no global entity pointers or cross-world state.
class NativePotionEffects {
    std::vector<NativePotionEffect> active;
public:
    void add(Mob* target,NativePotionEffect effect,double scale=1.0);
    void tick(Mob* target);
    int amplifier(int id) const;
    bool has(int id) const {return amplifier(id)>=0;}
    float movementMultiplier() const;
    float getConfusionSway() const;
    int modifyAttackDamage(int base) const;
    void clear() {active.clear();}
    void save(CompoundTag*) const;
    void load(CompoundTag*);
    const std::vector<NativePotionEffect>& entries() const {return active;}
};
#endif
