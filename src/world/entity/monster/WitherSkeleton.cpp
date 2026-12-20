#include "WitherSkeleton.h"
#include "../../item/Item.h"
#include "../../level/Level.h"
#include "../../../util/Mth.h"
#include "../../item/alchemy/NativePotionEffects.h"

WitherSkeleton::WitherSkeleton(Level* level)
: super(level),
  sword(Item::sword_stone, 1)
{
    health = getMaxHealth();
    entityRendererId = ER_SKELETON_RENDERER;
    textureName = "mob/wither_skeleton.png";
    attackDamage = 4;
    fireImmune = true;
}

int WitherSkeleton::getEntityTypeId() const {
    return MobTypes::WitherSkeleton;
}

ItemInstance* WitherSkeleton::getCarriedItem() {
    return &sword;
}

const char* WitherSkeleton::getAmbientSound() {
    return "mob.skeleton";
}

std::string WitherSkeleton::getHurtSound() {
    return "mob.skeletonhurt";
}

std::string WitherSkeleton::getDeathSound() {
    return "mob.skeletonhurt";
}

// Melee only: Wither Skeletons never draw a bow. Mirrors Monster::checkHurtTarget.
// Applies Wither effect (id 20) for 200 ticks (10 seconds) on hit (vanilla behavior).
void WitherSkeleton::checkHurtTarget(Entity* target, float distance) {
    if (attackTime <= 0 && distance < 2.0f && target->bb.y1 > bb.y0 && target->bb.y0 < bb.y1) {
        attackTime = getAttackTime();
        doHurtTarget(target);
        // Apply Wither effect (id 20, duration 200 ticks = 10s, amplifier 0)
        if (target->isMob()) {
            Mob* mob = (Mob*)target;
            mob->potionEffects.add(mob, NativePotionEffect(20, 200, 0));
        }
    }
}

void WitherSkeleton::dropDeathLoot() {
    // Coal plus bones, mirroring vanilla Wither Skeleton drops.
    int count = random.nextInt(3);
    for (int i = 0; i < count; i++) {
        spawnAtLocation(Item::coal->id, 1);
    }
    count = random.nextInt(3);
    for (int i = 0; i < count; i++) {
        spawnAtLocation(Item::bone->id, 1);
    }
    // 2.5% chance to drop wither skeleton skull (vanilla rate).
    if (random.nextInt(1000) < 25) {
        spawnAtLocation(Item::witherSkeletonSkull->id, 1);
    }
}
