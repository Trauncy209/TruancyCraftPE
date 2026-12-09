// Repro for the finite-Nether crash: FireTile::tick <-> Level::addToTickNextTick
// unbounded recursion under instaTick (stack overflow / SIGSEGV on Android).
// Finite Nether generation runs population springs with instaTick=true; fire
// patches on netherrack reschedule their own cell forever -> stack overflow.
// Expected AFTER fix: prints PASS and exits 0. BEFORE fix: crashes (SIGSEGV).
#include "NinecraftApp.h"
#include "AppConstants.h"
#include "AppPlatform.h"
#include "client/User.h"
#include "world/level/Level.h"
#include "world/level/LevelSettings.h"
#include "world/level/dimension/Dimension.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/tile/Tile.h"
#include "world/level/tile/FireTile.h"
#include "world/level/material/Material.h"
#include "world/level/biome/Biome.h"
#include "world/item/Item.h"
#include "server/ServerLevel.h"
#include <cstdio>

int main() {
	Material::initMaterials();
	Tile::initTiles();
	Biome::initBiomes();
	Item::initItems();
	Mth::initMth();

	printf("[fire-repro] Creating finite Nether level...\n"); fflush(stdout);
	MemoryLevelStorage* storage = new MemoryLevelStorage();
	LevelSettings settings(12345L, GameType::Creative);
	ServerLevel* nether = new ServerLevel(storage, "nether", settings, (int)LGV_ORIGINAL,
		Dimension::getNew(Dimension::NETHER));
	nether->getChunk(0, 0); // generate terrain so chunks exist

	// Find a netherrack column and put fire on top (infiniBurn: fire on netherrack).
	int bx = -1, by = -1, bz = -1;
	for (int x = 4; x < 12 && bx < 0; x++)
		for (int z = 4; z < 12 && bx < 0; z++)
			for (int y = 40; y < Level::DEPTH - 2; y++) {
				if (nether->getTile(x, y, z) == Tile::netherrack->id &&
					nether->isEmptyTile(x, y + 1, z)) { bx = x; by = y; bz = z; break; }
			}
	if (bx < 0) { printf("[fire-repro] FAIL: no netherrack column found\n"); return 1; }
	nether->setTile(bx, by + 1, bz, Tile::fire->id);
	printf("[fire-repro] Fire on netherrack at (%d,%d,%d)\n", bx, by + 1, bz); fflush(stdout);

	// This is exactly what finite-Nether generation does: instaTick=true while
	// a fire cell schedules its own tick.
	nether->instaTick = true;
	nether->addToTickNextTick(bx, by + 1, bz, Tile::fire->id, 10);
	nether->instaTick = false;

	printf("[fire-repro] PASS: no stack overflow; instaTick fire re-tick is bounded\n");
	return 0;
}