#include "LavaSlime.h"
#include "../../level/Level.h"

LavaSlime::LavaSlime(Level* level) : Slime(level) {
	fireImmune = true;
	walkingSpeed = 0.2f;
	health = getMaxHealth();
	textureName = "mob/lava_slime.png";
	entityRendererId = ER_SLIME_RENDERER;
}

bool LavaSlime::canSpawn() {
	return level->isUnobstructed(bb);
}
