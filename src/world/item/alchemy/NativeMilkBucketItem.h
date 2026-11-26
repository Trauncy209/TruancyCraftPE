#ifndef TCPE_NATIVE_MILK_BUCKET_ITEM_H
#define TCPE_NATIVE_MILK_BUCKET_ITEM_H
#include "../Item.h"
#include "../ItemInstance.h"
#include "../../entity/player/Player.h"
#include "../../entity/player/Inventory.h"
#include "../../level/Level.h"
// Vanilla item 335, not an additional BucketItem content value. Header-only so
// existing explicit Android source lists need no unowned build-file changes.
class NativeMilkBucketItem : public Item {
public:
    explicit NativeMilkBucketItem(int id) : Item(id) {setMaxStackSize(1);setMaxDamage(0);}
    int getUseDuration(ItemInstance*) override {return 32;}
    UseAnim::UseAnimation getUseAnimation() override {return UseAnim::drink;}
    ItemInstance* use(ItemInstance* item,Level* level,Player* player) override {
        if(!item||item->id!=id||item->count<=0||!level||!player||
           level->isJavaServerLevel())return item;
        // Client animation is harmless; completion is authoritative only.
        player->startUsingItem(*item,getUseDuration(item));
        return item;
    }
    ItemInstance useTimeDepleted(ItemInstance* item,Level* level,Player* player) override {
        if(!item||item->id!=id||item->count<=0||!level||!player||
           level->isClientSide||level->isJavaServerLevel())return item?*item:ItemInstance();
        if(!ItemInstance::matches(item,player->inventory->getSelected()))return *item;
        player->potionEffects.clear();
        player->syncNativePotionEffects();
        if(!player->abilities.instabuild) {
            // completeUsingItem copies this in-place value, not our return value.
            if(--item->count<=0)*item=ItemInstance(Item::bucket_empty);
            else {
                // Preserve legacy overstacked saves without losing a remainder.
                ItemInstance empty(Item::bucket_empty);
                if(!player->inventory->add(&empty))player->drop(new ItemInstance(empty),false);
            }
        }
        return *item;
    }
};
#endif
