#include "NativePotionEffects.h"
#include "../../entity/Mob.h"
#include "../../entity/monster/Zombie.h"
#include "../../entity/monster/Skeleton.h"
#include "../../level/Level.h"
#include "../../../nbt/CompoundTag.h"
#include "../../../nbt/ListTag.h"
#include <cmath>
#include <algorithm>
namespace {
// Keep the normal damage/death/invulnerability lifecycle, but not physical
// armor absorption: the pinned reference uses DamageSource::magic.
void magicHurt(Mob* target,int amount) {
    struct Restore { Mob* target;bool value;~Restore(){target->bypassArmor=value;} } restore={target,target->bypassArmor};
    target->bypassArmor=true;
    target->hurt(NULL,amount);
}
}
void NativePotionEffects::add(Mob* m,NativePotionEffect e,double scale) {
    if(!m||!m->level||m->level->isClientSide||m->level->isJavaServerLevel()||e.id<=0||e.id>19||e.duration<=0||e.amplifier<0||e.amplifier>4)return;
    // Reference undead inversion, including PigZombie (a Zombie subclass).
    bool undead=dynamic_cast<Zombie*>(m)||dynamic_cast<Skeleton*>(m);
    if(e.id==6||e.id==7) {
        int amount=(int)(scale*(6<<e.amplifier)+.5);
        if((e.id==6)!=undead)m->heal(amount);else magicHurt(m,amount);
        return;
    }
    if(undead&&(e.id==10||e.id==19))return;
    e.duration=(int)(e.duration*scale+.5);if(e.duration<=0)return;
    for(size_t i=0;i<active.size();++i)if(active[i].id==e.id) {
        if(e.amplifier>active[i].amplifier)active[i]=e;
        else if(e.amplifier==active[i].amplifier)active[i].duration=std::max(e.duration,active[i].duration);
        return;
    }
    active.push_back(e);
}
void NativePotionEffects::tick(Mob* m) {
    if(!m||!m->level||m->level->isClientSide||m->level->isJavaServerLevel())return;
    for(size_t i=0;i<active.size();) {
        NativePotionEffect& e=active[i];
        int period=e.id==10?(50>>e.amplifier):e.id==19?(25>>e.amplifier):0;
        if((e.id==10||e.id==19)&&(period<=0||e.duration%period==0)) {
            if(e.id==10&&m->health<m->getMaxHealth())m->heal(1);
            if(e.id==19&&m->health>1)magicHurt(m,1);
        }
        if(--e.duration<=0)active.erase(active.begin()+i);else ++i;
    }
}
int NativePotionEffects::amplifier(int id) const {
    for(size_t i=0;i<active.size();++i)if(active[i].id==id)return active[i].amplifier;return -1;
}
float NativePotionEffects::movementMultiplier() const {
    float value=1;
    if(has(1))value*=1+.2f*(amplifier(1)+1);
    if(has(2))value*=std::max(0.f,1-.15f*(amplifier(2)+1));
    return value;
}
int NativePotionEffects::modifyAttackDamage(int base) const {
    if(has(5))base+=3<<(amplifier(5));
    if(has(18))base-=2<<(amplifier(18));
    return std::max(0,base);
}
void NativePotionEffects::save(CompoundTag* tag) const {
    ListTag* list=new ListTag();
    for(size_t i=0;i<active.size();++i) {
        CompoundTag* e=new CompoundTag();e->putByte("Id",active[i].id);e->putByte("Amplifier",active[i].amplifier);e->putInt("Duration",active[i].duration);list->add(e);
    }
    tag->put("ActiveEffects",list);
}
void NativePotionEffects::load(CompoundTag* tag) {
    active.clear();if(!tag->contains("ActiveEffects",Tag::TAG_List))return;
    ListTag* list=tag->getList("ActiveEffects");
    for(int i=0;i<list->size()&&i<32;++i) {
        Tag* t=list->get(i);if(!t||t->getId()!=Tag::TAG_Compound)continue;
        CompoundTag* e=static_cast<CompoundTag*>(t);
        if(!e->contains("Id",Tag::TAG_Byte)||!e->contains("Amplifier",Tag::TAG_Byte)||!e->contains("Duration",Tag::TAG_Int))continue;
        int id=e->getByte("Id"),amp=e->getByte("Amplifier"),duration=e->getInt("Duration");
        if(id<=0||id>19||amp<0||amp>4||duration<=0||duration>1200000)continue;
        bool exists=false;for(size_t j=0;j<active.size();++j)if(active[j].id==id)exists=true;
        if(!exists)active.push_back(NativePotionEffect(id,duration,amp));
    }
}

// Confusion (nausea) effect: id 9, camera sway
// 4jcraft GameRenderer.cpp:692 applies camera rotation when player has confusion
float NativePotionEffects::getConfusionSway() const {
    if (has(9)) {
        int amp = amplifier(9);
        // Sway intensity increases with amplifier
        return 0.5f + 0.3f * amp;
    }
    return 0.0f;
}
