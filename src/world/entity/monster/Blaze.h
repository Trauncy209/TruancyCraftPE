#ifndef NET_MINECRAFT_WORLD_ENTITY_MONSTER__Blaze_H__
#define NET_MINECRAFT_WORLD_ENTITY_MONSTER__Blaze_H__

#include "Monster.h"

class Blaze : public Monster {
public:
	Blaze(Level* level);
	virtual int getMaxHealth() { return 20; }
	virtual int getEntityTypeId() const { return 37; }
	virtual void readAdditionalSaveData(CompoundTag* tag) {}
	virtual void addAdditonalSaveData(CompoundTag* tag) {}
	virtual void aiStep();
	virtual bool isOnFire() { return isCharged(); }

	bool isCharged();
	void setCharged(bool value);

protected:
	virtual void checkHurtTarget(Entity* target, float distance);
	virtual void causeFallDamage(float distance) {}
	virtual bool isDarkEnoughToSpawn() { return true; }

	float allowedHeightOffset;
	int nextHeightOffsetChangeTick;
	int attackCounter;
	bool charged;
};

#endif
