#ifndef NET_MINECRAFT_WORLD_ENTITY_MONSTER__LavaSlime_H__
#define NET_MINECRAFT_WORLD_ENTITY_MONSTER__LavaSlime_H__

#include "Slime.h"

class LavaSlime : public Slime {
public:
	LavaSlime(Level* level);
	virtual bool canSpawn();
	virtual int getArmorValue() { return slimeSize * 3; }
	virtual int getLightColor(float a) { return (15 << 20) | (15 << 4); }
	virtual float getBrightness(float a) { return 1.0f; }
	virtual bool isOnFire() { return false; }
	virtual int getAttackDamage() { return Slime::getAttackDamage() + 2; }

protected:
	virtual void jumpFromGround() {
		yd = 0.42f + slimeSize * 0.1f;
		hasImpulse = true;
	}
	virtual int getJumpDelay() { return Slime::getJumpDelay() * 4; }
	virtual void decreaseSquish() { targetSquish *= 0.90f; }
	virtual void causeFallDamage(float distance) {}
};

#endif
