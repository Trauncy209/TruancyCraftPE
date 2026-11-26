#include "Fireball.h"
#include "../Mob.h"
#include "../../level/Level.h"
#include "../../level/tile/Tile.h"
#include "../../phys/HitResult.h"
#include "../../../nbt/CompoundTag.h"
#include "../../../network/RakNetInstance.h"
#include "../../../network/packet/AddEntityPacket.h"
#include <cmath>

Fireball::Fireball(Level* l, bool s) : Entity(l), ownerId(0), small(s), xPower(0), yPower(0), zPower(0), life(0) {
    fireImmune = true;
    setSize(s ? 0.3125f : 1.0f, s ? 0.3125f : 1.0f);
}
Fireball::Fireball(Level* l, Mob* owner, float dx, float dy, float dz, bool s) : Fireball(l, s) {
    ownerId = owner->entityId;
    setPos(owner->x, owner->y + owner->bbHeight / 2 + 0.5f, owner->z);
    float d = std::sqrt(dx*dx + dy*dy + dz*dz);
    if (d > 0.0001f) { xPower = dx/d*0.1f; yPower = dy/d*0.1f; zPower = dz/d*0.1f; }
}
void Fireball::tick() {
    if (removed) return;
    Entity::tick();
    // Remote presentation never decides collisions, damage or removal.
    if (level->isClientSide) {
        if (level->isJavaServerLevel()) return;
        setPos(x+xd,y+yd,z+zd);
        xd=(xd+xPower)*0.95f; yd=(yd+yPower)*0.95f; zd=(zd+zPower)*0.95f;
        level->addParticle("smoke",x,y+0.5f,z,0,0,0);
        return;
    }
    if (++life > 600 || isInWater()) { remove(); return; }
    Vec3 from(x,y,z), to(x+xd,y+yd,z+zd);
    HitResult hit = level->clip(from,to);
    if (hit.isHit()) to = hit.pos;
    Entity* victim = NULL;
    float nearest = from.distanceTo(to);
    EntityList objects = level->getEntities(this,bb.expand(xd,yd,zd).grow(1,1,1));
    for (Entity* e : objects) {
        if (!e->isPickable() || e->removed || (e->entityId == ownerId && life < 25)) continue;
        HitResult h = e->bb.grow(0.3f,0.3f,0.3f).clip(from,to);
        if (h.isHit() && from.distanceTo(h.pos) <= nearest) { nearest = from.distanceTo(h.pos); victim=e; to=h.pos; }
    }
    if (!level->isClientSide && (victim || hit.isHit())) {
        setPos(to.x,to.y,to.z);
        Entity* owner = level->getEntity(ownerId);
        if (victim) {
            if (!small || !victim->isFireImmune()) {
                int damage = (!small && victim->getEntityTypeId() == 39 && owner && owner->isPlayer()) ? 1000 : (small ? 5 : 6);
                if (victim->hurt(owner ? owner : this, damage) && small) victim->onFire = 100;
            }
        }
        if (!small) level->explode(owner ? owner : this,x,y,z,1.0f,true);
        else if (!victim && hit.type == TILE) {
            int tx=hit.x,ty=hit.y,tz=hit.z;
            switch(hit.f) { case 0:--ty;break;case 1:++ty;break;case 2:--tz;break;case 3:++tz;break;case 4:--tx;break;case 5:++tx;break; }
            if (level->getTile(tx,ty,tz)==0) level->setTile(tx,ty,tz,51);
        }
        remove(); return;
    }
    setPos(x+xd,y+yd,z+zd);
    xd=(xd+xPower)*0.95f; yd=(yd+yPower)*0.95f; zd=(zd+zPower)*0.95f;
    syncNativeState();
    level->addParticle("smoke",x,y+0.5f,z,0,0,0);
}
bool Fireball::hurt(Entity* source,int) {
    if (small || !source || level->isClientSide) return false;
    float yaw=source->yRot*3.14159265f/180, pitch=source->xRot*3.14159265f/180;
    xd=-std::sin(yaw)*std::cos(pitch); yd=-std::sin(pitch); zd=std::cos(yaw)*std::cos(pitch);
    xPower=xd*0.1f;yPower=yd*0.1f;zPower=zd*0.1f;ownerId=source->entityId;life=0;
    syncNativeState();
    return true;
}
void Fireball::syncNativeState() {
    if (level->isClientSide || level->isJavaServerLevel() || !level->raknetInstance) return;
    AddEntityPacket* state = new AddEntityPacket(this);
    state->correction = true;
    // World transport owns the packet and supplies dimension/epoch scope.
    level->raknetInstance->send(state);
}
void Fireball::addAdditonalSaveData(CompoundTag* t) {
    t->putFloat("PowerX",xPower);t->putFloat("PowerY",yPower);t->putFloat("PowerZ",zPower);t->putInt("Life",life);
    // Runtime entity IDs are not stable across load; do not persist ownerId.
}
void Fireball::readAdditionalSaveData(CompoundTag* t) {
    xPower=t->getFloat("PowerX");yPower=t->getFloat("PowerY");zPower=t->getFloat("PowerZ");life=t->getInt("Life");ownerId=0;
    if (!std::isfinite(xPower)||!std::isfinite(yPower)||!std::isfinite(zPower)||std::fabs(xPower)>1||std::fabs(yPower)>1||std::fabs(zPower)>1) remove();
}
