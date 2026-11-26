#ifndef TCPE_THROWN_POTION_H
#define TCPE_THROWN_POTION_H
#include "../../entity/projectile/Throwable.h"
#include <string>
class ThrownPotion:public Throwable {
public:
    static const int TYPE=87; // new native entity type; see brewing-INTEGRATION.md
    int potion;
    ThrownPotion(Level* level);
    ThrownPotion(Level* level,Mob* owner,int potion);
    int getEntityTypeId() const {return TYPE;}
    int getAuxData() {return potion;}
    int getNativeOwnerId() const {return ownerId;}
    void setNativeOwnerId(int id) {ownerId=id;}
    void tick() override;
    void addAdditonalSaveData(CompoundTag*);
    void readAdditionalSaveData(CompoundTag*);
protected:
    float getGravity() {return .05f;}
    float getThrowPower() {return .5f;}
    float getThrowUpAngleOffset() {return -20.f;}
    void onHit(const HitResult&);
private:
    std::string nativeOwnerName;
    void resolveNativeOwner();
};
#endif
