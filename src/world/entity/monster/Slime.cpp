#include "Slime.h"

Slime::Slime(Level* level) : Mob(level) {
	slimeSize = 1;
	jumpDelay = 0;
	targetSquish = 0.5f;
	currentSquish = 0.5f;
	hasImpulse = false;
	setSize(0.5f + slimeSize * 0.5f, 0.5f + slimeSize * 0.5f);
	health = getMaxHealth();
	textureName = "mob/slime.png";
	entityRendererId = ER_SLIME_RENDERER;
}

void Slime::aiStep() {
	Mob::aiStep();

	currentSquish += (targetSquish - currentSquish) * 0.3f;
	targetSquish *= 0.9f;

	if (onGround && hasImpulse) {
		jumpFromGround();
		hasImpulse = false;
	}

	if (onGround) {
		jumpDelay--;
		if (jumpDelay <= 0 && hasImpulse) {
			jumpDelay = getJumpDelay();
		}
	}
}
