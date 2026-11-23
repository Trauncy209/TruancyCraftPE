// Debug: trace trySpawnPortal step by step
#include "world/level/Level.h"
#include "world/level/LevelSettings.h"
#include "world/level/dimension/Dimension.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/tile/Tile.h"
#include "world/level/tile/PortalTile.h"
#include "world/level/tile/FireTile.h"
#include "world/level/material/Material.h"
#include "world/level/biome/Biome.h"
#include "server/ServerLevel.h"
#include <cstdio>

int main() {
    Material::initMaterials(); Tile::initTiles(); Biome::initBiomes();
    MemoryLevelStorage storage;
    LevelSettings settings(12345L, GameType::Creative);
    Dimension* normal = Dimension::getNew(0);
    ServerLevel* lv = new ServerLevel(&storage, "debug", settings, (int)LGV_ORIGINAL, normal);
    lv->getChunk(0, 0);

    int O = Tile::obsidian->id;
    int F = Tile::fire->id;

    // Build frame: x3..6, y7..11, z4. Interior x4..5, y8..10 = air.
    for (int x = 3; x <= 6; x++)
        for (int y = 7; y <= 11; y++) {
            bool isInterior = (x >= 4 && x <= 5 && y >= 8 && y <= 10);
            lv->setTileNoUpdate(x, y, 4, isInterior ? 0 : O);
        }

    // Place fire at interior bottom-left
    lv->setTileNoUpdate(4, 8, 4, F);
    printf("[dbg] fire id = %d, obsidian id = %d\n", F, O);
    printf("[dbg] tile(4,8,4) = %d (should be fire %d)\n", lv->getTile(4,8,4), F);

    // Now trace trySpawnPortal(4, 8, 4)
    int x = 4, y = 8, z = 4;
    int xd = 0, zd = 0;
    if (lv->getTile(x-1,y,z) == O || lv->getTile(x+1,y,z) == O) xd = 1;
    if (lv->getTile(x,y,z-1) == O || lv->getTile(x,y,z+1) == O) zd = 1;
    printf("[dbg] xd=%d zd=%d\n", xd, zd);

    if (xd == zd) { printf("[dbg] FAIL: xd==zd\n"); delete lv; return 1; }

    // Corner check
    int cornerT = lv->getTile(x - xd, y, z - zd);
    printf("[dbg] corner tile(%d,%d,%d) = %d (0=air)\n", x-xd, y, z-zd, cornerT);
    if (cornerT == 0) { x -= xd; z -= zd; printf("[dbg] shifted to x=%d z=%d\n", x, z); }

    // Validate frame
    for (int xx = -1; xx <= 2; xx++) {
        for (int yy = -1; yy <= 3; yy++) {
            bool edge = (xx==-1)||(xx==2)||(yy==-1)||(yy==3);
            if ((xx==-1||xx==2)&&(yy==-1||yy==3)) continue;
            int tx = x + xd*xx, ty = y+yy, tz = z + zd*yy;
            int t = lv->getTile(tx, ty, tz);
            if (edge) {
                if (t != O) { printf("[dbg] FAIL edge (%d,%d,%d) = %d != obsidian %d\n", tx,ty,tz,t,O); delete lv; return 1; }
            } else {
                if (t != 0 && t != F) { printf("[dbg] FAIL interior (%d,%d,%d) = %d (not air/fire)\n", tx,ty,tz,t); delete lv; return 1; }
            }
        }
    }
    printf("[dbg] Frame validation PASSED\n");

    // Spawn
    lv->noNeighborUpdate = true;
    for (int xx = 0; xx < 2; xx++)
        for (int yy = 0; yy < 3; yy++)
            lv->setTile(x + xd*xx, y+yy, z + zd*xx, Tile::portalTile->id);
    lv->noNeighborUpdate = false;

    int count = 0;
    for (int x2 = 4; x2 <= 5; x2++)
        for (int y2 = 8; y2 <= 10; y2++)
            if (lv->getTile(x2,y2,4) == Tile::portalTile->id) count++;
    printf("[dbg] Portal tiles spawned: %d\n", count);

    delete lv;
    return count == 6 ? 0 : 1;
}
