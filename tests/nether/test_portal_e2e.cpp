// End-to-end portal traversal test:
// 1. Create NinecraftApp (real Minecraft subclass)
// 2. Set level (overworld) + player manually
// 3. Call changeDimension(NETHER) — the REAL code path
// 4. Verify player is in Nether, coords scaled 1:8
// 5. Call changeDimension(0) — return to overworld
// 6. Verify player is back, coords scaled back 8:1
#include "NinecraftApp.h"
#include "AppConstants.h"
#include "AppPlatform.h"
#include "client/User.h"
#include "world/level/Level.h"
#include "world/level/LevelSettings.h"
#include "world/level/dimension/Dimension.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/tile/Tile.h"
#include "world/level/material/Material.h"
#include "world/level/biome/Biome.h"
#include "world/item/Item.h"
#include "world/entity/player/Player.h"
#include "client/player/LocalPlayer.h"
#include "server/ServerLevel.h"
#include <cstdio>

int main() {
	Material::initMaterials();
	Tile::initTiles();
	Biome::initBiomes();
	Item::initItems();
	Mth::initMth();

	printf("[e2e] Creating NinecraftApp...\n"); fflush(stdout);
	NinecraftApp* app = new NinecraftApp();
	Minecraft::instance = app;

	// Create overworld level
	MemoryLevelStorage* storage = new MemoryLevelStorage();
	Dimension* overworld = Dimension::getNew(0);
	LevelSettings settings(12345L, GameType::Creative);
	ServerLevel* overLevel = new ServerLevel(storage, "overworld", settings, (int)LGV_ORIGINAL, overworld);
	overLevel->getChunk(0, 0); // generate a chunk so player can stand

	printf("[e2e] Overworld created. dim id=%d\n", overLevel->dimension->id); fflush(stdout);

	// Create a player and cast to LocalPlayer* (changeDimension only uses Player members)
	Player* player = new Player(overLevel, true);
	player->moveTo(32.5f, 64.0f, 32.5f, 0, 0);
	overLevel->addEntity(player);

	// Set app members directly (bypass setLevel which needs gameMode etc.)
	app->level = overLevel;
	app->player = (LocalPlayer*)player;

	printf("[e2e] Player at (%.1f, %.1f, %.1f) in overworld (dim 0)\n",
		player->x, player->y, player->z); fflush(stdout);

	// === CROSS INTO NETHER ===
	printf("[e2e] Calling changeDimension(NETHER=-1)...\n"); fflush(stdout);
	app->changeDimension(Dimension::NETHER);

	bool pass = 1;

	// Verify: level switched to Nether
	if (app->level->dimension->id != Dimension::NETHER) {
		printf("[e2e] FAIL: level dim id = %d (expected -1)\n", app->level->dimension->id);
		pass = 0;
	} else {
		printf("[e2e] PASS: level is now Nether (dim -1)\n");
	}

	// Verify: player is in Nether level
	if (player->level != app->level) {
		printf("[e2e] FAIL: player->level != app->level\n");
		pass = 0;
	} else {
		printf("[e2e] PASS: player->level == app->level (Nether)\n");
	}

	// Verify: coords scaled 1:8 (32.5 -> 4.0625)
	float expectedX = 32.5f / 8.0f;
	float expectedZ = 32.5f / 8.0f;
	if (fabsf(player->x - expectedX) > 0.01f || fabsf(player->z - expectedZ) > 0.01f) {
		printf("[e2e] FAIL: player at (%.4f, %.4f) expected (%.4f, %.4f)\n",
			player->x, player->z, expectedX, expectedZ);
		pass = 0;
	} else {
		printf("[e2e] PASS: coords scaled 1:8 -> (%.4f, %.4f)\n", player->x, player->z);
	}

	// Verify: netherLevel was created
	if (!app->netherLevel) {
		printf("[e2e] FAIL: netherLevel is NULL\n");
		pass = 0;
	} else {
		printf("[e2e] PASS: netherLevel created\n");
	}

	// Verify: Nether level has actual terrain (netherrack)
	app->netherLevel->getChunk(0, 0);
	int netherrackCount = 0;
	for (int x = 0; x < 16; x++)
		for (int z = 0; z < 16; z++)
			for (int y = 0; y < Level::DEPTH; y++)
				if (app->netherLevel->getTile(x, y, z) == Tile::netherrack->id)
					netherrackCount++;
	printf("[e2e] Nether chunk has %d netherrack blocks\n", netherrackCount); fflush(stdout);
	if (netherrackCount < 100) {
		printf("[e2e] FAIL: too few netherrack blocks in Nether\n");
		pass = 0;
	} else {
		printf("[e2e] PASS: Nether terrain is real (%d netherrack)\n", netherrackCount);
	}

	// === RETURN TO OVERWORLD ===
	printf("[e2e] Calling changeDimension(0) to return...\n"); fflush(stdout);
	app->changeDimension(0);

	// Verify: back in overworld
	if (app->level->dimension->id != 0) {
		printf("[e2e] FAIL: level dim id = %d (expected 0)\n", app->level->dimension->id);
		pass = 0;
	} else {
		printf("[e2e] PASS: level is back to overworld (dim 0)\n");
	}

	// Verify: coords scaled back 8:1 (4.0625 -> 32.5)
	float expectedX2 = expectedX * 8.0f;
	float expectedZ2 = expectedZ * 8.0f;
	if (fabsf(player->x - expectedX2) > 0.1f || fabsf(player->z - expectedZ2) > 0.1f) {
		printf("[e2e] FAIL: player at (%.4f, %.4f) expected (~%.4f, ~%.4f)\n",
			player->x, player->z, expectedX2, expectedZ2);
		pass = 0;
	} else {
		printf("[e2e] PASS: coords scaled back 8:1 -> (%.4f, %.4f)\n", player->x, player->z);
	}

	printf("[e2e] RESULT: %s\n", pass ? "PASS - full portal traversal works (overworld -> Nether -> overworld)" : "FAIL");
	return pass ? 0 : 1;
}
