#ifndef NET_MINECRAFT_WORLD_ITEM_NETHERSTALKSEEDITEM_H
#define NET_MINECRAFT_WORLD_ITEM_NETHERSTALKSEEDITEM_H
#include "SeedItem.h"
#include "ItemInstance.h"
#include "../entity/player/Player.h"
#include "../level/Level.h"
#include "../level/tile/Tile.h"

class NetherStalkSeedItem : public SeedItem {
public:
    explicit NetherStalkSeedItem(int id) : SeedItem(id,Tile::netherStalk->id,Tile::hellSand->id) {}
    bool useOn(ItemInstance* stack,Player* player,Level* level,int x,int y,int z,
               int face,float,float,float) override {
        if (!stack || stack->count<=0 || !player || !level || face!=1 ||
            level->isClientSide || level->isJavaServerLevel() ||
            level->getTile(x,y,z)!=Tile::hellSand->id || !level->isEmptyTile(x,y+1,z)) return false;
        if (!level->setTile(x,y+1,z,Tile::netherStalk->id)) return false;
        if (!player->abilities.instabuild) --stack->count;
        return true;
    }
};
#endif
