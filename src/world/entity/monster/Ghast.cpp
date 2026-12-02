#include "Ghast.h"
#include "../projectile/Fireball.h"
#include "../player/Player.h"
#include "../../level/Level.h"
#include "../../Difficulty.h"
#include "../../../nbt/CompoundTag.h"
#include "NetherTarget.h"
#include <cmath>
#include <algorithm>
Ghast::Ghast(Level* l) : FlyingMob(l), floatDuration(0), targetId(0),retargetTime(0),charge(0),oldCharge(0),xTarget(0),yTarget(0),zTarget(0) {
    setSize(4,4);health=getMaxHealth();fireImmune=true;
    entityData.define(16, (SynchedEntityData::TypeChar)0);
    textureName="mob/ghast.png";entityRendererId=ER_GHAST_RENDERER;
}
void Ghast::tick() {
    oldCharge=charge;
    FlyingMob::tick();
    if(!level->isClientSide && level->difficulty==Difficulty::PEACEFUL) remove();
}
bool Ghast::canReach(float tx,float ty,float tz,float distance) {
    if(distance<0.001f) return true;
    AABB box=bb;
    for(int i=0;i<int(std::ceil(distance));++i) {
        box.move((tx-x)/distance,(ty-y)/distance,(tz-z)/distance);
        if(!level->getCubes(this,box).empty() || level->containsAnyLiquid(box)) return false;
    }
    return true;
}
void Ghast::updateAi() {
    if(level->isClientSide) return;
    checkDespawn();
    float dx=xTarget-x,dy=yTarget-y,dz=zTarget-z;
    float d=std::sqrt(dx*dx+dy*dy+dz*dz);
    if(d<1 || d>60) {
        xTarget=x+(random.nextFloat()*2-1)*16;yTarget=y+(random.nextFloat()*2-1)*16;zTarget=z+(random.nextFloat()*2-1)*16;
        dx=xTarget-x;dy=yTarget-y;dz=zTarget-z;d=std::sqrt(dx*dx+dy*dy+dz*dz);
    }
    if(floatDuration--<=0) {
        floatDuration=random.nextInt(5)+2;
        if(d>0.001f && canReach(xTarget,yTarget,zTarget,d)) {xd+=dx/d*0.1f;yd+=dy/d*0.1f;zd+=dz/d*0.1f;}
        else {xTarget=x;yTarget=y;zTarget=z;}
    }
    // Collision boxes deliberately omit liquids. Check the swept velocity too:
    // residual momentum can otherwise carry a valid air route into lava.
    AABB next=bb;next.move(xd,yd,zd);
    if(level->containsAnyLiquid(bb)||level->containsAnyLiquid(next)){
        xd=zd=0;yd=0.2f;
        xTarget=x;yTarget=std::min(float(level->maxBuildHeight()-bbHeight),y+8);zTarget=z;
        floatDuration=0;
    }
    Entity* target=level->getEntity(targetId);
    if(!target || target->removed || !target->isAlive() || retargetTime--<=0) {
        target=nearestNetherTarget(this,100);targetId=target?target->entityId:0;retargetTime=20;
    }
    if(target && target->distanceToSqr(this)<64*64 && canSee(target)) {
        float dx=target->x-x,dy=(target->bb.y0+target->bb.y1)/2-(y+bbHeight/2),dz=target->z-z;
        yRot=-std::atan2(dx,dz)*180/3.14159265f;
        if(charge==10) level->levelEvent(NULL,1007,int(x),int(y),int(z),0);
        if(++charge==20) {
            level->levelEvent(NULL,1008,int(x),int(y),int(z),0);
            float horizontal=std::sqrt(dx*dx+dz*dz);
            float muzzleX=x+(horizontal>0?dx/horizontal*4:0);
            float muzzleY=y+bbHeight/2+0.5f;
            float muzzleZ=z+(horizontal>0?dz/horizontal*4:0);
            Fireball* ball=new Fireball(level,this,target->x-muzzleX,
                (target->bb.y0+target->bb.y1)/2-muzzleY,target->z-muzzleZ);
            ball->setPos(muzzleX,muzzleY,muzzleZ);
            level->addEntity(ball);charge=-40;
        }
    } else if(charge>0) --charge;
    syncCharge();
}
bool Ghast::canSpawn() { return level->difficulty>Difficulty::PEACEFUL && random.nextInt(20)==0 && Mob::canSpawn(); }
void Ghast::dropDeathLoot() {
    for(int n=random.nextInt(2);n>0;--n) spawnAtLocation(370,1);
    for(int n=random.nextInt(3);n>0;--n) spawnAtLocation(289,1);
}
void Ghast::addAdditonalSaveData(CompoundTag* t) { Mob::addAdditonalSaveData(t);t->putInt("Charge",charge); }
void Ghast::readAdditionalSaveData(CompoundTag* t) { Mob::readAdditionalSaveData(t);charge=t->getInt("Charge");if(charge < -40 || charge>20) charge=0;oldCharge=charge;syncCharge(); }
