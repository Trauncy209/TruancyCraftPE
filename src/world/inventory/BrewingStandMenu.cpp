#include "BrewingStandMenu.h"
#include "../entity/player/Player.h"
#include "../entity/player/Inventory.h"
#include "../level/Level.h"
#include <algorithm>
void BrewingStandMenu::broadcastChanges() {
    ContainerMenu::broadcastChanges();
    if(listener&&lastBrewTime!=stand->brewTime) {listener->setContainerData(this,0,stand->brewTime);lastBrewTime=stand->brewTime;}
}
void BrewingStandMenu::setListener(IContainerListener* l) {
    ContainerMenu::setListener(l);if(l)l->setContainerData(this,0,stand->brewTime);
}
bool BrewingStandMenu::validSlots(const std::vector<ItemInstance>& items) {
    if(items.size()!=4)return false;
    for(int i=0;i<4;++i)if(!BrewingStandTileEntity::accepts(i,items[i]))return false;
    return true;
}
bool BrewingStandMenu::transfer(Player* p,bool fromStand,int source,int dest,int count) {
    if(!p||!p->level||p->level->isClientSide||p->level->isJavaServerLevel()||!stand->stillValid(p)||count<=0)return false;
    if(fromStand) {
        ItemInstance* item=stand->getItem(source);
        if(!item||item->isNull()||item->count<=0)return false;
        ItemInstance taken=*item;taken.count=std::min(count,item->count);
        // Inventory::add can partially accept; remove ONLY what was accepted.
        const int wanted=taken.count;p->inventory->add(&taken);
        const int moved=wanted-std::max(0,taken.count);
        if(moved<=0)return false;
        stand->removeItem(source,moved);broadcastChanges();return true;
    }
    if(source<Inventory::MAX_SELECTION_SIZE||source>=p->inventory->getContainerSize()||dest<0||dest>=4)return false;
    ItemInstance* item=p->inventory->getItem(source);
    if(!item||item->isNull()||item->count<=0)return false;
    ItemInstance value=*stand->getItem(dest);
    if(!value.isNull()&&value.count>0&&!value.sameItem(item))return false;
    int existing=value.isNull()?0:value.count;
    int amount=std::min(count,std::min(item->count,(dest<3?1:64)-existing));
    if(amount<=0)return false;
    value=*item;value.count=existing+amount;
    if(!BrewingStandTileEntity::accepts(dest,value))return false;
    stand->setItem(dest,&value);item->count-=amount;
    if(item->count<=0)p->inventory->clearSlot(source);
    broadcastChanges();return true;
}
