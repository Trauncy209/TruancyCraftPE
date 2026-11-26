#ifndef TCPE_BREWING_STAND_TILE_H
#define TCPE_BREWING_STAND_TILE_H
#include "EntityTile.h"
class BrewingStandTile: public EntityTile {
public:
    BrewingStandTile(int id);
    bool isSolidRender() {return false;}
    bool isCubeShaped() {return false;}
    int getRenderShape() {return SHAPE_BREWING_STAND;}
    TileEntity* newTileEntity();
    bool use(Level*,int,int,int,Player*);
    int getResource(int,Random*) {return 379;}
    void onRemove(Level*,int,int,int);
    void animateTick(Level*,int,int,int,Random*);
    void addAABBs(Level*,int,int,int,const AABB*,std::vector<AABB>&);
};
#endif
