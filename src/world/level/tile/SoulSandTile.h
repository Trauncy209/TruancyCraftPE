#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE_SOULSANDTILE_H
#define NET_MINECRAFT_WORLD_LEVEL_TILE_SOULSANDTILE_H
#include "Tile.h"
#include "../../entity/Entity.h"

class SoulSandTile : public Tile {
public:
    SoulSandTile(int id,int tex) : Tile(id,tex,Material::sand) {}
    AABB* getAABB(Level*,int x,int y,int z) override {
        tmpBB=AABB(x,y,z,x+1,y+.875f,z+1);
        return &tmpBB;
    }
    void entityInside(Level*,int,int,int,Entity* entity) override {
        entity->xd*=.4f; entity->zd*=.4f;
    }
};
#endif
