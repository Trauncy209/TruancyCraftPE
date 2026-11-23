#include "Blaze.h"
#include "../../level/Level.h"

Blaze::Blaze(Level* level) : Monster(level) {
	fireImmune = true;
	attackDamage = 6;
	allowedHeightOffset = 0.5f;
	nextHeightOffsetChangeTick = 0;
	attackCounter = 0;
	charged = false;
	setSize(0.9f, 1.8f);
	health = getMaxHealth();
	textureName = "mob/blaze.png";
	entityRendererId = ER_BLAZE_RENDERER;
}

void Blaze::aiStep() {
	if (!level->isClientSide) {
		nextHeightOffsetChangeTick--;
		if (nextHeightOffsetChangeTick <= 0) {
			nextHeightOffsetChangeTick = 100;
			allowedHeightOffset = 0.5f + (float)random.nextGaussian() * 3.0f;
		}

		Mob* target = getTarget();
		if (target && (target->y + target->getHeadHeight()) > (y + getHeadHeight() + allowedHeightOffset)) {
			yd = yd + (0.3f - yd) * 0.3f;
		}
	}

	// Slow falling
	if (!onGround && yd < 0) {
		yd *= 0.6f;
	}

	Monster::aiStep();
}

void Blaze::checkHurtTarget(Entity* target, float distance) {
	if (attackTime <= 0 && distance < 2.0f) {
		attackTime = 20;
		doHurtTarget(target);
	} else if (distance < 30.0f) {
		attackCounter++;
		if (attackCounter == 1) {
			attackTime = 60;
			charged = true;
		} else if (attackCounter <= 4) {
			attackTime = 20;
		} else {
			attackTime = 100;
			attackCounter = 0;
			charged = false;
		}
	}
}

bool Blaze::isCharged() { return charged; }
void Blaze::setCharged(bool value) { charged = value; }
