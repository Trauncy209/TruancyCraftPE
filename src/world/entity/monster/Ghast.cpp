#include "Ghast.h"
#include "../../level/Level.h"

Ghast::Ghast(Level* level) : Monster(level) {
	attackDamage = 4;
	idleTime = 0;
	attackDelay = 0;
	yawTarget = 0;
	pitchTarget = 0;
	setSize(10.0f, 10.0f);
	health = getMaxHealth();
	textureName = "mob/ghast.png";
	entityRendererId = ER_GHAST_RENDERER;
}

void Ghast::aiStep() {
	if (!level->isClientSide) {
		idleTime++;
		if (idleTime > 100) {
			// Pick a new drift direction
			idleTime = 0;
			yawTarget = random.nextFloat() * 360.0f;
			pitchTarget = (random.nextFloat() - 0.5f) * 30.0f;
		}

		Mob* target = getTarget();
		if (target && attackDelay <= 0) {
			// Home toward target
			yawTarget = (float)(atan2(target->z - z, target->x - x) * 180.0 / 3.14159) - 90.0f;
			pitchTarget = 0;
			attackDelay = 20;
		}
		if (attackDelay > 0) attackDelay--;
	}

	// Drift
	float speed = 0.02f;
	yd = (yd + (pitchTarget * 0.01f - yd) * 0.1f);
	yRot = yRot + (yawTarget - yRot) * 0.1f;
	xd = (float)(sin(yRot * 0.017453292) * speed);
	zd = (float)(-cos(yRot * 0.017453292) * speed);

	Monster::aiStep();
}

void Ghast::checkHurtTarget(Entity* target, float distance) {
	if (attackTime <= 0 && distance < 12.0f) {
		attackTime = 40;
		doHurtTarget(target);
	}
}
