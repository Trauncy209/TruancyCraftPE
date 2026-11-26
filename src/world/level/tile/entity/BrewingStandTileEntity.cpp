#include "BrewingStandTileEntity.h"
#include "../../../item/alchemy/PotionBrewing.h"
#include "../../../entity/player/Player.h"
#include "../../Level.h"
#include "../../../../nbt/ListTag.h"
#include <algorithm>
BrewingStandTileEntity::BrewingStandTileEntity():TileEntity(TileEntityType::BrewingStand),Container(ContainerType::BREWING_STAND),brewTime(0),ingredientId(0) {}
ItemInstance* BrewingStandTileEntity::getItem(int s) {return s>=0&&s<4?&items[s]:NULL;}
bool BrewingStandTileEntity::accepts(int s,const ItemInstance& i) {
    if(s<0||s>3)return false;
    if(i.isNull()||i.count==0)return true;
    return s<3?(i.id==373&&i.count==1):(*PotionBrewing::formula(i.id)!=0&&i.count>0&&i.count<=64);
}
void BrewingStandTileEntity::setItem(int s,ItemInstance* i) {
    if(s<0||s>3)return;
    // Network snapshots and persistence share the same fixed slot contract.
    if(!i||i->isNull()||i->count==0)items[s].setNull();
    else if(accepts(s,*i))items[s]=*i;
    else return;
    setChanged();
}
ItemInstance BrewingStandTileEntity::removeItem(int s,int count) {
    if(s<0||s>3||count<=0||items[s].isNull())return ItemInstance();
    ItemInstance result=items[s].remove(std::min(count,items[s].count));
    if(items[s].count<=0)items[s].setNull();
    setChanged();return result;
}
bool BrewingStandTileEntity::stillValid(Player* p) {
    return p&&level&&p->level==level&&!isRemoved()&&level->getTileEntity(x,y,z)==this&&p->distanceToSqr(x+.5f,y+.5f,z+.5f)<=64;
}
bool BrewingStandTileEntity::isBrewable() const {
    if(items[3].isNull()||items[3].count<=0)return false;
    for(int i=0;i<3;++i)if(!items[i].isNull()&&items[i].id==373&&PotionBrewing::changes(items[i].getAuxValue(),items[3].id))return true;
    return false;
}
void BrewingStandTileEntity::doBrew() {
    if(!isBrewable())return;
    for(int i=0;i<3;++i)if(!items[i].isNull()&&items[i].id==373&&PotionBrewing::changes(items[i].getAuxValue(),items[3].id))
        items[i].setAuxValue(PotionBrewing::mix(items[i].getAuxValue(),items[3].id));
    if(--items[3].count<=0)items[3].setNull();
    setChanged();
}
int BrewingStandTileEntity::getPotionBits() const {
    int mask=0;for(int i=0;i<3;++i)if(!items[i].isNull()&&items[i].count>0)mask|=1<<i;return mask;
}
void BrewingStandTileEntity::tick() {
    if(!level||level->isClientSide||level->isJavaServerLevel())return;
    if(brewTime>0) {
        // Check ingredient identity BEFORE completion: no last-tick substitution.
        if(!isBrewable()||ingredientId!=items[3].id)brewTime=0;
        else if(--brewTime==0)doBrew();
        setChanged();
    } else if(isBrewable()) {brewTime=PotionBrewing::BREW_TICKS;ingredientId=items[3].id;setChanged();}
    const int bits=getPotionBits();
    if(level->getData(x,y,z)!=bits)level->setData(x,y,z,bits);
}
void BrewingStandTileEntity::load(CompoundTag* tag) {
    TileEntity::load(tag);
    for(int i=0;i<4;++i)items[i].setNull();
    ListTag* list=tag->contains("Items",Tag::TAG_List)?tag->getList("Items"):NULL;
    for(int n=0;list&&n<list->size();++n) {
        Tag* entry=list->get(n);if(!entry||entry->getId()!=Tag::TAG_Compound)continue;
        CompoundTag* t=static_cast<CompoundTag*>(entry);
        if(!t->contains("Slot",Tag::TAG_Byte))continue;
        int s=t->getByte("Slot");ItemInstance* i=ItemInstance::fromTag(t);
        if(i) {if(s>=0&&s<4&&accepts(s,*i))items[s]=*i;delete i;}
    }
    brewTime=tag->getShort("BrewTime");if(brewTime<0||brewTime>400)brewTime=0;
    ingredientId=tag->contains("Ingredient",Tag::TAG_Int)?tag->getInt("Ingredient"):items[3].id;
}
bool BrewingStandTileEntity::save(CompoundTag* tag) {
    if(!TileEntity::save(tag))return false;
    tag->putShort("BrewTime",brewTime);tag->putInt("Ingredient",ingredientId);
    ListTag* list=new ListTag();
    for(int s=0;s<4;++s)if(!items[s].isNull()&&items[s].count>0) {
        CompoundTag* t=new CompoundTag();t->putByte("Slot",s);items[s].save(t);list->add(t);
    }
    tag->put("Items",list);return true;
}
