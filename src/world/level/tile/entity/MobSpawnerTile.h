#ifndef TCPE_MOB_SPAWNER_TILE_H
#define TCPE_MOB_SPAWNER_TILE_H
#include "../EntityTile.h"
#include "../../material/Material.h"
#include "MobSpawnerTileEntity.h"
class MobSpawnerTile : public EntityTile {
public:
    explicit MobSpawnerTile(int id) : EntityTile(id,65,Material::metal) {}
    TileEntity* newTileEntity() { return new MobSpawnerTileEntity(); }
    bool isSolidRender() { return false; }
    int getResource(int data,Random* random) { return 0; }
    int getResourceCount(Random* random) { return 0; }
};
#endif
