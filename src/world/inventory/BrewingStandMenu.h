#ifndef TCPE_BREWING_STAND_MENU_H
#define TCPE_BREWING_STAND_MENU_H
#include "ContainerMenu.h"
#include "../level/tile/entity/BrewingStandTileEntity.h"
class BrewingStandMenu: public ContainerMenu {
    int lastBrewTime;
public:
    BrewingStandTileEntity* stand;
    BrewingStandMenu(BrewingStandTileEntity* s):ContainerMenu(s,s->runningId),lastBrewTime(-1),stand(s) {containerType=ContainerType::BREWING_STAND;}
    void setData(int id,int value) {if(id==0&&value>=0&&value<=400)stand->brewTime=value;}
    void broadcastChanges();
    void setListener(IContainerListener* listener);
    // Validate the entire transaction result BEFORE committing inventory deltas.
    static bool validSlots(const std::vector<ItemInstance>& items);
    bool transfer(Player*,bool fromStand,int source,int destination,int count);
};
#endif
