#ifndef NET_MINECRAFT_WORLD_ENTITY_MONSTER__LavaSlime_H__
#define NET_MINECRAFT_WORLD_ENTITY_MONSTER__LavaSlime_H__
#include "Slime.h"
class LavaSlime : public Slime {
public:
    LavaSlime(Level*);
    int getEntityTypeId() const override {return 38;}
    bool canSpawn() override;
    int getArmorValue() override {return slimeSize*3;}
    int getLightColor(float) {return (15<<20)|(15<<4);}
    float getBrightness(float) override {return 1;}
    bool isOnFire() override {return false;}
protected:
    const char* getSquishSound() override {return slimeSize>1?"mob.magmacube.big":"mob.magmacube.small";}
    const char* getJumpSound() override {return "mob.magmacube.jump";}
    int getAttackDamage() override {return slimeSize+2;}
    bool isDealsDamage() override {return true;}
    void jumpFromGround() override {yd=0.42f+slimeSize*0.1f;}
    int getJumpDelay() override {return Slime::getJumpDelay()*4;}
    void decreaseSquish() override {targetSquish*=0.9f;}
    Slime* createChild() override {return new LavaSlime(level);}
    int getDeathLoot() override {return 0;}
    void dropDeathLoot() override;
};
#endif
