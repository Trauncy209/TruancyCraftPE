#ifndef TCPE_BREWING_STAND_SCREEN_H
#define TCPE_BREWING_STAND_SCREEN_H
#include "BaseContainerScreen.h"
#include "../components/Button.h"
#include "../../../world/inventory/BrewingStandMenu.h"
class BrewingStandScreen:public BaseContainerScreen {
    BrewingStandTileEntity* stand;
    std::vector<Button*> owned;
    int selected,page;
    bool remoteOwned;
    void refresh();
public:
    BrewingStandScreen(Player*,BrewingStandTileEntity*);
    ~BrewingStandScreen();
    void init();
    void tick();
    void render(int,int,float);
    void buttonClicked(Button*);
    bool renderGameBehind() {return false;}
};
#endif
