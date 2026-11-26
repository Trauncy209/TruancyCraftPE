#ifndef NET_MINECRAFT_WORLD_ENTITY_MONSTER__Slime_H__
#define NET_MINECRAFT_WORLD_ENTITY_MONSTER__Slime_H__
#include "../Mob.h"
#include "../EntityTypes.h"
class Slime : public Mob {
public:
    Slime(Level*);
    int getMaxHealth() override { return slimeSize*slimeSize; }
    int getEntityTypeId() const override { return 55; }
    int getCreatureBaseType() const override { return MobTypes::BaseEnemy; }
    void readAdditionalSaveData(CompoundTag*) override;
    void addAdditonalSaveData(CompoundTag*) override;
    void tick() override;
    void remove() override;
    void playerTouch(Player*) override;
    bool canSpawn() override;
    int getSlimeSize() const { return slimeSize; }
    int getSize() const { return slimeSize; }
    void setSlimeSize(int size);
    void applySynchedSize();
    float getSquish(float a) const { return oldSquish+(currentSquish-oldSquish)*a; }
protected:
    int slimeSize,jumpDelay;
    float targetSquish,currentSquish,oldSquish;
    bool split;
    void updateAi() override;
    virtual const char* getSquishSound() {return slimeSize>1?"mob.slime.big":"mob.slime.small";}
    virtual const char* getJumpSound() {return getSquishSound();}
    std::string getHurtSound() override {return getSquishSound();}
    std::string getDeathSound() override {return getSquishSound();}
    virtual Slime* createChild();
    virtual int getJumpDelay() { return 10+random.nextInt(20); }
    virtual void decreaseSquish() { targetSquish*=0.6f; }
    void jumpFromGround() override { yd=0.42f; }
    virtual bool isDealsDamage() { return slimeSize>1; }
    virtual int getAttackDamage() { return slimeSize; }
    int getDeathLoot() override { return slimeSize==1 ? 341 : 0; }
    void causeFallDamage(float) override {}
};
#endif
