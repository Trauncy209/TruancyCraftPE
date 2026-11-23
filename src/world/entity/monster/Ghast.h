#ifndef NET_MINECRAFT_WORLD_ENTITY_MONSTER__Ghast_H__
#define NET_MINECRAFT_WORLD_ENTITY_MONSTER__Ghast_H__

#include "Monster.h"

class Ghast : public Monster {
public:
	Ghast(Level* level);
	virtual int getMaxHealth() { return 10; }
	virtual int getEntityTypeId() const { return 39; }
	virtual void readAdditionalSaveData(CompoundTag* tag) {}
	virtual void addAdditonalSaveData(CompoundTag* tag) {}
	virtual void aiStep();

protected:
	virtual void checkHurtTarget(Entity* target, float distance);
	virtual void causeFallDamage(float distance) {}
	virtual bool isDarkEnoughToSpawn() { return true; }

	int idleTime;
	int attackDelay;
	float yawTarget;
	float pitchTarget;
};

#endif
