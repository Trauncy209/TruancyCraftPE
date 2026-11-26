#ifndef TCPE_BREWING_STAND_ITEM_H
#define TCPE_BREWING_STAND_ITEM_H
#include "Item.h"
#include "ItemInstance.h"
#include "../level/Level.h"
#include "../entity/player/Player.h"
class BrewingStandItem:public Item {
public:
    BrewingStandItem(int id):Item(id) {setMaxDamage(0);}
    bool useOn(ItemInstance* i,Player* p,Level* l,int x,int y,int z,int face,float cx,float cy,float cz) {
        if(!i||!p||!l||l->isJavaServerLevel()||i->count<=0||face<0||face>5||l->adventureSettings.immutableWorld)return false;
        static const int dx[]={0,0,0,0,-1,1},dy[]={-1,1,0,0,0,0},dz[]={0,0,-1,1,0,0};
        x+=dx[face];y+=dy[face];z+=dz[face];
        if(!l->inRange(x,y,z)||!l->mayPlace(117,x,y,z,false,face))return false;
        if(l->isClientSide)return false; // native authoritative action executes on server
        if(!l->setTileAndData(x,y,z,117,0))return false;
        if(!p->abilities.instabuild)--i->count;
        return true;
    }
};
#endif
