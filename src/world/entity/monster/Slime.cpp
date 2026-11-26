#include "NetherTarget.h"
#include "Slime.h"
#include "../player/Player.h"
#include "../../level/Level.h"
#include "../../Difficulty.h"
#include "../../../nbt/CompoundTag.h"
Slime::Slime(Level* l) : Mob(l),slimeSize(1),jumpDelay(10+random.nextInt(20)),targetSquish(0),currentSquish(0),oldSquish(0),split(false) {
    entityData.define(16, (SynchedEntityData::TypeChar)1);
    heightOffset=0;setSlimeSize(1<<random.nextInt(3));
    textureName="mob/slime.png";entityRendererId=ER_SLIME_RENDERER;
}
void Slime::setSlimeSize(int size) {
    slimeSize=size<1?1:(size>4?4:size);
    entityData.set(16, (SynchedEntityData::TypeChar)slimeSize);
    setSize(0.6f*slimeSize,0.6f*slimeSize);setPos(x,y,z);health=getMaxHealth();
}
void Slime::applySynchedSize() {
    int size=entityData.getByte(16);
    size=size<1?1:(size>4?4:size);
    if (size==slimeSize) return;
    slimeSize=size;
    // Metadata changes resize the remote hitbox without healing damaged mobs.
    setSize(0.6f*size,0.6f*size);setPos(x,y,z);
}
void Slime::updateAi() {
    checkDespawn();
    Player* p=nearestNetherTarget(this,16);
    if(p) lookAt(p,10,20);
    if(onGround && --jumpDelay<=0) {
        jumpDelay=getJumpDelay();if(p) jumpDelay/=3;
        jumping=true;xxa=1-random.nextFloat()*2;yya=slimeSize;
        // Reference jump sound is the squish cue (also for magma), size > 1.
        if(slimeSize>1) level->playSound(this,getSquishSound(),0.4f*slimeSize,
            ((random.nextFloat()-random.nextFloat())*0.2f+1.0f)*0.8f);
    } else {jumping=false;if(onGround) xxa=yya=0;}
}
void Slime::tick() {
    if(level->isClientSide) applySynchedSize();
    if(!level->isClientSide && level->difficulty==Difficulty::PEACEFUL) { Entity::remove();return; }
    oldSquish=currentSquish;currentSquish+=(targetSquish-currentSquish)*0.5f;
    bool wasGround=onGround;
    Mob::tick();
    if(onGround && !wasGround) {
        targetSquish=-0.5f;
        // Reference ordinary slime lands audibly only above size 2; magma always.
        if(slimeSize>2 || getEntityTypeId()==38)
            level->playSound(this,getSquishSound(),0.4f*slimeSize,
                ((random.nextFloat()-random.nextFloat())*0.2f+1.0f)/0.8f);
    }
    else if(!onGround && wasGround) targetSquish=1;
    decreaseSquish();
    // Level's entity loop calls playerTouch only for some entity categories;
    // explicitly handle slime contact using the real spatial collision query.
    if(!level->isClientSide && health>0) {
        EntityList nearby=level->getEntities(this,bb.grow(0.2f,0,0.2f));
        for(Entity* e:nearby) if(e->isPlayer()) playerTouch(static_cast<Player*>(e));
    }
}
void Slime::playerTouch(Player* p) {
    float reach=0.6f*slimeSize;
    if(!level->isClientSide && health>0 && isDealsDamage() && p->bb.y1>bb.y0 && p->bb.y0<bb.y1 && distanceToSqr(p)<reach*reach && canSee(p)) {
        if(p->hurt(this,getAttackDamage())) level->playSound(this,"mob.slimeattack",1,
            (random.nextFloat()-random.nextFloat())*0.2f+1.0f);
    }
}
Slime* Slime::createChild() {return new Slime(level);}
void Slime::remove() {
    if(removed) return;
    if(!split && !level->isClientSide && health<=0 && slimeSize>1) {
        split=true;
        int count=2+random.nextInt(3);
        for(int i=0;i<count;++i) {
            if(i && level->countInstanceOfType(getEntityTypeId())>=35) break;
            Slime* child=createChild();child->setSlimeSize(slimeSize/2);
            child->moveTo(x+(i%2-0.5f)*slimeSize/4,y+0.5f,z+(i/2-0.5f)*slimeSize/4,random.nextFloat()*360,0);
            level->addEntity(child);
        }
    }
    Mob::remove();
}
bool Slime::canSpawn() { return level->difficulty>Difficulty::PEACEFUL && y<40 && Mob::canSpawn() && random.nextInt(10)==0; }
void Slime::addAdditonalSaveData(CompoundTag* t) {Mob::addAdditonalSaveData(t);t->putInt("Size",slimeSize-1);t->putInt("JumpDelay",jumpDelay);}
void Slime::readAdditionalSaveData(CompoundTag* t) {
    // Size first: setSlimeSize initializes fresh health; Mob then restores damage.
    if(t->contains("Size")) setSlimeSize(t->getInt("Size")+1);
    Mob::readAdditionalSaveData(t);jumpDelay=t->getInt("JumpDelay");if(jumpDelay<0||jumpDelay>240) jumpDelay=10;
}
