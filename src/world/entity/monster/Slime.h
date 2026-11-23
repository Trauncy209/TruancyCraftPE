#ifndef NET_MINECRAFT_WORLD_ENTITY_MONSTER__Slime_H__
#define NET_MINECRAFT_WORLD_ENTITY_MONSTER__Slime_H__

#include "../Mob.h"

class Slime : public Mob {
	typedef Mob super;
public:
	Slime(Level* level);
	virtual int getMaxHealth() { return 16; }
	virtual int getEntityTypeId() const { return 38; }
	virtual void readAdditionalSaveData(CompoundTag* tag) {}
	virtual void addAdditonalSaveData(CompoundTag* tag) {}

	virtual void aiStep();

protected:
	int slimeSize;
	int jumpDelay;
	float targetSquish;
	float currentSquish;
	bool hasImpulse;

	virtual int getJumpDelay() { return 10 + random.nextInt(10); }
	virtual void decreaseSquish() { targetSquish *= 0.85f; }
	virtual void jumpFromGround() {
		yd = 0.42f + slimeSize * 0.1f;
		hasImpulse = true;
	}
	virtual bool isDealsDamage() { return true; }
	virtual int getAttackDamage() { return slimeSize * 2; }
	virtual void causeFallDamage(float distance) {}
};

#endif
