// Real entity-tick path: use Level::tick() (the production loop) with a Blaze
// present, to confirm no crash in the actual tick path (my earlier direct m->tick()
// segfault was a minimal-harness artifact). Also confirms the overworld (normal)
// level ticks cleanly as a regression.
#include "NinecraftApp.h"
#include "AppPlatform.h"
#include "world/level/Level.h"
#include "world/level/LevelSettings.h"
#include "world/level/dimension/Dimension.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/tile/Tile.h"
#include "world/level/material/Material.h"
#include "world/level/biome/Biome.h"
#include "world/item/Item.h"
#include "server/ServerLevel.h"
#include "world/entity/MobFactory.h"
#include "world/entity/EntityTypes.h"
#include <cstdio>

int main() {
	Material::initMaterials(); Tile::initTiles(); Biome::initBiomes(); Item::initItems(); Mth::initMth();
	int pass = 1;

	// Nether level with a Blaze, run through real Level::tick()
	MemoryLevelStorage storage;
	LevelSettings settings(12345L, GameType::Survival);
	Dimension* hell = Dimension::getNew(Dimension::NETHER);
	ServerLevel* lv = new ServerLevel(&storage, "nether_tick", settings, (int)LGV_ORIGINAL, hell);
	lv->getChunk(0,0);

	Mob* blaze = MobFactory::CreateMob(MobTypes::Blaze, lv);
	if (!blaze) { printf("[tick] FAIL: Blaze not constructible\n"); return 1; }
	blaze->moveTo(8.5f, 64.0f, 8.5f, 0, 0);
	lv->addEntity(blaze);

	printf("[tick] Running Level::tick() 60x with a Blaze in the Nether...\n"); fflush(stdout);
	for (int t = 0; t < 60; t++) lv->tick();
	printf("[tick] Nether Level::tick() 60x: no crash, blaze hp=%.0f\n", blaze->health); fflush(stdout);

	// Overworld regression: normal level ticks cleanly
	MemoryLevelStorage ostorage;
	Dimension* over = Dimension::getNew(0);
	ServerLevel* olv = new ServerLevel(&ostorage, "over_tick", settings, (int)LGV_ORIGINAL, over);
	olv->getChunk(0,0);
	printf("[tick] Running overworld Level::tick() 60x...\n"); fflush(stdout);
	for (int t = 0; t < 60; t++) olv->tick();
	printf("[tick] Overworld Level::tick() 60x: no crash\n"); fflush(stdout);

	printf("[tick] RESULT: PASS - real Level::tick() path handles Nether mobs + overworld\n");
	return pass ? 0 : 1;
}
