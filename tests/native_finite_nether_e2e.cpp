// End-to-end finite Nether generation with the instaTick fix in place.
#include "NinecraftApp.h"
#include "world/level/Level.h"
#include "world/level/LevelSettings.h"
#include "world/level/dimension/Dimension.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/tile/Tile.h"
#include "world/level/material/Material.h"
#include "world/level/biome/Biome.h"
#include "world/item/Item.h"
#include "server/ServerLevel.h"
#include <cstdio>
int main() {
    Material::initMaterials(); Tile::initTiles(); Biome::initBiomes();
    Item::initItems(); Mth::initMth();
    MemoryLevelStorage* storage = new MemoryLevelStorage();
    LevelSettings settings(12345L, GameType::Creative);
    ServerLevel* nether = new ServerLevel(storage, "nether", settings, (int)LGV_ORIGINAL,
        Dimension::getNew(Dimension::NETHER));
    int chunks = 0;
    for (int cx = 0; cx < 4; cx++) for (int cz = 0; cz < 4; cz++) {
        nether->getChunk(cx, cz); chunks++;
    }
    int netherrack = 0;
    for (int x = 0; x < 64; x++) for (int z = 0; z < 64; z++)
        for (int y = 0; y < Level::DEPTH; y++)
            if (nether->getTile(x, y, z) == Tile::netherrack->id) netherrack++;
    printf("[e2e] chunks=%d netherrack=%d\n", chunks, netherrack);
    if (netherrack < 1000) { printf("[e2e] FAIL: too little terrain\n"); return 1; }
    printf("[e2e] PASS: finite Nether generation with instaTick fix is stable\n");
    return 0;
}
