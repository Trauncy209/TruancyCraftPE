#include "Blaze.h"
#include "../../level/Level.h"
#include "../projectile/Fireball.h"
#include "../../../nbt/CompoundTag.h"
#include <cmath>

Blaze::Blaze(Level* level) : Monster(level) {
	fireImmune = true;
	attackDamage = 6;
	allowedHeightOffset = 0.5f;
	nextHeightOffsetChangeTick = 0;
	attackCounter = 0;
	entityData.define(16, (SynchedEntityData::TypeChar)0);
    playerKill = false;
	setSize(0.9f, 1.8f);
	health = getMaxHealth();
	textureName = "mob/blaze.png";
	entityRendererId = ER_BLAZE_RENDERER;
}

void Blaze::aiStep() {
	if (!level->isClientSide) {
        if(isInWater()) hurt(NULL,1);
		nextHeightOffsetChangeTick--;
		if (nextHeightOffsetChangeTick <= 0) {
			nextHeightOffsetChangeTick = 100;
			allowedHeightOffset = 0.5f + (float)random.nextGaussian() * 3.0f;
		}

		Entity* target = getAttackTarget();
		if (target && (target->y + target->getHeadHeight()) > (y + getHeadHeight() + allowedHeightOffset)) {
			yd = yd + (0.3f - yd) * 0.3f;
		}
	}

	// Slow falling
	if (!onGround && yd < 0) {
		yd *= 0.6f;
	}

	// Reference ambient fire trigger; world listener retains dimension routing.
    if(random.nextInt(24)==0)
        level->playSound(x+0.5f,y+0.5f,z+0.5f,"fire.fire",
            1.0f+random.nextFloat(),random.nextFloat()*0.7f+0.3f);
	Monster::aiStep();
}

void Blaze::checkHurtTarget(Entity* target, float distance) {
    if (attackTime <= 0 && distance < 2 && target->bb.y1 > bb.y0 && target->bb.y0 < bb.y1) {
        attackTime=20; doHurtTarget(target);
    } else if (distance < 30) {
        // Aim from the same muzzle height used by Fireball's constructor.
        float dx=target->x-x, dy=(target->bb.y0+target->bb.y1)/2-(y+bbHeight/2+0.5f), dz=target->z-z;
        if (attackTime == 0) {
            ++attackCounter;
            if (attackCounter==1) { attackTime=60; setCharged(true); }
            else if (attackCounter<=4) attackTime=6;
            else { attackTime=100;attackCounter=0;setCharged(false); }
            if (attackCounter>1) {
                float spread=std::sqrt(distance)*0.5f;
                level->levelEvent(NULL,1009,int(x),int(y),int(z),0);
                level->addEntity(new Fireball(level,this,dx+random.nextGaussian()*spread,dy,dz+random.nextGaussian()*spread,true));
            }
        }
        yRot=std::atan2(dz,dx)*180/3.14159265f-90;
        holdGround=true;
    }
}
bool Blaze::canSpawn() { return level->difficulty>0 && Mob::canSpawn(); }

void Blaze::die(Entity* source) {
    playerKill=source && source->isPlayer();
    Monster::die(source);
}
void Blaze::dropDeathLoot() {
    if(!playerKill) return;
    // Native IDs: blaze rod 369, glowstone dust 348 (4J finite-world supplement).
    for(int n=random.nextInt(2);n>0;--n) spawnAtLocation(369,1);
    for(int n=random.nextInt(3);n>0;--n) spawnAtLocation(348,1);
}
void Blaze::addAdditonalSaveData(CompoundTag* t) {
    Mob::addAdditonalSaveData(t); t->putInt("Volley",attackCounter);t->putByte("Charged",isCharged());
}
void Blaze::readAdditionalSaveData(CompoundTag* t) {
    Mob::readAdditionalSaveData(t);attackCounter=t->getInt("Volley");
    if(attackCounter<0 || attackCounter>4) attackCounter=0;
    setCharged(attackCounter>0 && t->getByte("Charged"));
}
