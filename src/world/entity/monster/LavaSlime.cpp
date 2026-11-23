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
	return level->difficulty>0 && Mob::canSpawn();
}
void LavaSlime::dropDeathLoot() {
    if(slimeSize>1) for(int n=random.nextInt(4)-2;n>0;--n) spawnAtLocation(378,1);
}
