#ifndef TCPE_BREWING_STAND_TILE_ENTITY_H
#define TCPE_BREWING_STAND_TILE_ENTITY_H
#include "TileEntity.h"
#include "../../../Container.h"
class BrewingStandTileEntity: public TileEntity, public Container {
public:
    BrewingStandTileEntity();
    ItemInstance items[4];
    int brewTime, ingredientId;
    ItemInstance* getItem(int slot);
    void setItem(int slot,ItemInstance* item);
    ItemInstance removeItem(int slot,int count);
    std::string getName() const {return "Brewing Stand";}
    int getMaxStackSize() const {return 64;}
    int getContainerSize() const {return 4;}
    bool stillValid(Player* player);
    void startOpen() {}
    void stopOpen() {}
    bool shouldSave() {return true;}
    void load(CompoundTag* tag);
    bool save(CompoundTag* tag);
    void tick();
    bool isBrewable() const;
    void doBrew();
    int getPotionBits() const;
    static bool accepts(int slot,const ItemInstance& item);
};
#endif
