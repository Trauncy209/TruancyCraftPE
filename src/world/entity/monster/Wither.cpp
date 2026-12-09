#include "Wither.h"
#include "../projectile/Fireball.h"
#include "../player/Player.h"
#include "../../level/Level.h"
#include "../../Difficulty.h"
#include "../../../nbt/CompoundTag.h"
#include "NetherTarget.h"
#include "../../item/Item.h"
#include <cmath>
#include <algorithm>

Wither::Wither(Level* l) : FlyingMob(l), charge(0), oldCharge(0), targetId(0), retargetTime(0), xTarget(0), yTarget(0), zTarget(0) {
    setSize(0.9f, 3.5f);
    health = getMaxHealth();
    fireImmune = true;
    entityData.define(16, (SynchedEntityData::TypeChar)0);
    textureName = "mob/wither.png";
    entityRendererId = ER_WITHER_RENDERER;
}

void Wither::tick() {
    oldCharge = charge;
    FlyingMob::tick();
    if (!level->isClientSide && level->difficulty == Difficulty::PEACEFUL) remove();
}

void Wither::updateAi() {
    if (level->isClientSide) return;
    checkDespawn();

    float dx = xTarget - x, dy = yTarget - y, dz = zTarget - z;
    float d = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (d < 1 || d > 60) {
        xTarget = x + (random.nextFloat() * 2 - 1) * 16;
        yTarget = y + (random.nextFloat() * 2 - 1) * 16;
        zTarget = z + (random.nextFloat() * 2 - 1) * 16;
        dx = xTarget - x; dy = yTarget - y; dz = zTarget - z;
        d = std::sqrt(dx * dx + dy * dy + dz * dz);
    }

    if (retargetTime-- <= 0) {
        Entity* target = level->getEntity(targetId);
        if (!target || target->removed || !target->isAlive()) {
            target = nearestNetherTarget(this, 100);
            targetId = target ? target->entityId : 0;
            retargetTime = 20;
        }

        if (target && target->distanceToSqr(this) < 64 * 64 && canSee(target)) {
            float tdx = target->x - x, tdy = (target->bb.y0 + target->bb.y1) / 2 - (y + bbHeight / 2), tdz = target->z - z;
            yRot = -std::atan2(tdx, tdz) * 180 / 3.14159265f;

            if (charge == 10) level->levelEvent(NULL, 1007, int(x), int(y), int(z), 0);
            if (++charge == 20) {
                level->levelEvent(NULL, 1008, int(x), int(y), int(z), 0);
                float horizontal = std::sqrt(tdx * tdx + tdz * tdz);
                float muzzleX = x + (horizontal > 0 ? tdx / horizontal * 2 : 0);
                float muzzleY = y + bbHeight / 2 + 0.5f;
                float muzzleZ = z + (horizontal > 0 ? tdz / horizontal * 2 : 0);

                // Fire three wither skulls in a spread
                for (int i = -1; i <= 1; ++i) {
                    float spread = i * 0.3f;
                    Fireball* ball = new Fireball(level, this,
                        target->x - muzzleX + spread,
                        (target->bb.y0 + target->bb.y1) / 2 - muzzleY,
                        target->z - muzzleZ);
                    ball->setPos(muzzleX, muzzleY, muzzleZ);
                    level->addEntity(ball);
                }
                charge = -40;
            }
        } else if (charge > 0) --charge;
    }

    // Contact damage: vanilla wither hurts on touch/dash.
    Entity* near = level->getEntity(targetId);
    if (near && near->isAlive() && near->distanceToSqr(this) < 9 && attackTime <= 0) {
        attackTime = 20;
        near->hurt(this, 8);
    }

    entityData.set(16, (SynchedEntityData::TypeChar)(charge > 10 ? 1 : 0));

    // Hover movement
    if (random.nextInt(5) == 0) {
        xd += (random.nextFloat() * 2 - 1) * 0.05f;
        zd += (random.nextFloat() * 2 - 1) * 0.05f;
    }
    yd += (yTarget - y) * 0.01f;
}

void Wither::dropDeathLoot() {
    // Nether star guaranteed (vanilla: the wither is its only source).
    spawnAtLocation(Item::netherStar->id, 1);
}

void Wither::addAdditonalSaveData(CompoundTag* t) {
    Mob::addAdditonalSaveData(t);
    t->putInt("Charge", charge);
}

void Wither::readAdditionalSaveData(CompoundTag* t) {
    Mob::readAdditionalSaveData(t);
    charge = t->getInt("Charge");
    if (charge < -40 || charge > 20) charge = 0;
    oldCharge = charge;
    entityData.set(16, (SynchedEntityData::TypeChar)(charge > 10 ? 1 : 0));
}