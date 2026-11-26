#ifndef TCPE_POTION_ITEM_H
#define TCPE_POTION_ITEM_H
#include "../Item.h"
#include "../ItemInstance.h"
class PotionItem:public Item {
public:
    PotionItem(int id):Item(id) {setMaxStackSize(1);setMaxDamage(0);setStackedByData(true);}
    int getIcon(int auxValue) {return (auxValue & 16384) ? 10+9*16 : 12+8*16;}
    int getUseDuration(ItemInstance*) {return 32;}
    UseAnim::UseAnimation getUseAnimation() {return UseAnim::drink;}
    ItemInstance* use(ItemInstance*,Level*,Player*);
    ItemInstance useTimeDepleted(ItemInstance*,Level*,Player*);
    std::string getDescriptionId(const ItemInstance*) const;
};
class GlassBottleItem:public Item {
public:
    GlassBottleItem(int id):Item(id) {setMaxDamage(0);}
    bool useOn(ItemInstance*,Player*,Level*,int,int,int,int,float,float,float);
    ItemInstance* use(ItemInstance*,Level*,Player*);
};
#endif
