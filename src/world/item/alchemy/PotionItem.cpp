#include "PotionItem.h"
#include "PotionBrewing.h"
#include "ThrownPotion.h"
#include "NativePotionEffects.h"
#include "../../entity/player/Player.h"
#include "../../entity/player/Inventory.h"
#include "../../level/Level.h"
#include "../../level/material/Material.h"
#include "../../phys/HitResult.h"
ItemInstance* PotionItem::use(ItemInstance* i,Level* l,Player* p) {
    if(!i||i->count<=0||!p||!l||l->isJavaServerLevel())return i;
    if(PotionBrewing::isThrowable(i->getAuxValue())) {
        if(!l->isClientSide) {
            l->addEntity(new ThrownPotion(l,p,i->getAuxValue()));
            l->playSound(p,"random.bow",.5f,.4f/(l->random.nextFloat()*.4f+.8f));
            if(!p->abilities.instabuild)--i->count;
        }
    } else p->startUsingItem(*i,32);
    return i;
}
ItemInstance PotionItem::useTimeDepleted(ItemInstance* i,Level* l,Player* p) {
    if(!i||i->count<=0||!p||!l||l->isClientSide||l->isJavaServerLevel()||PotionBrewing::isThrowable(i->getAuxValue()))return i?*i:ItemInstance();
    // Do not grant an effect from a stale use-item copy after an inventory
    // transaction moved/replaced the selected source during the drink timer.
    if(!ItemInstance::matches(i,p->inventory->getSelected()))return *i;
    const std::vector<NativePotionEffect> effects=PotionBrewing::effects(i->getAuxValue());
    for(size_t n=0;n<effects.size();++n)p->potionEffects.add(p,effects[n]);
    if(!p->abilities.instabuild) {
        // Player::completeUsingItem copies the mutated useItem, not the return
        // value. Change it in place so the empty bottle survives that real path.
        if(--i->count<=0) {*i=ItemInstance(374,1,0);return *i;}
        ItemInstance bottle(374,1,0);if(!p->inventory->add(&bottle))p->drop(new ItemInstance(bottle),false);
    }
    return *i;
}
std::string PotionItem::getDescriptionId(const ItemInstance* i) const {
    if(!i||i->getAuxValue()==0)return "Water Bottle";
    const std::vector<NativePotionEffect> effects=PotionBrewing::effects(i->getAuxValue());
    std::string name="Potion";
    if(effects.empty()) {
        int value=i->getAuxValue()&0x7f;
        name=value==16?"Awkward Potion":value==32?"Thick Potion":"Mundane Potion";
    } else {
        switch(effects[0].id) {
        case 1:name="Potion of Swiftness";break;case 2:name="Potion of Slowness";break;
        case 5:name="Potion of Strength";break;case 6:name="Potion of Healing";break;
        case 7:name="Potion of Harming";break;case 10:name="Potion of Regeneration";break;
        case 12:name="Potion of Fire Resistance";break;case 14:name="Potion of Invisibility";break;
        case 16:name="Potion of Night Vision";break;case 18:name="Potion of Weakness";break;
        case 19:name="Potion of Poison";break;
        }
        if(effects[0].amplifier)name+=" II";
    }
    if(PotionBrewing::isThrowable(i->getAuxValue()))name="Splash "+name;
    return name;
}
bool GlassBottleItem::useOn(ItemInstance* i,Player* p,Level* l,int x,int y,int z,int,float,float,float) {
    if(!i||i->count<=0||!p||!l||l->isClientSide||l->isJavaServerLevel()||!l->inRange(x,y,z)||l->getMaterial(x,y,z)!=Material::water)return false;
    ItemInstance water(373,1,0);
    if(--i->count<=0)*i=water;
    else if(!p->inventory->add(&water))p->drop(new ItemInstance(water),false);
    return true;
}
ItemInstance* GlassBottleItem::use(ItemInstance* i,Level* l,Player* p) {
    if(!i||!l||!p||l->isClientSide||l->isJavaServerLevel())return i;
    Vec3 from=p->getPos(1),dir=p->getViewVector(1);
    HitResult hit=l->clip(from,from.add(dir.x*5,dir.y*5,dir.z*5),true);
    if(hit.type==TILE)useOn(i,p,l,hit.x,hit.y,hit.z,hit.f,0,0,0);
    return i;
}
