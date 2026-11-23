// Tile registry integrity: verify NO tile ID collisions among the Nether additions,
// and that original TCPE tiles (tallgrass=31) are NOT clobbered.
#include "world/level/Level.h"
#include "world/level/tile/Tile.h"
#include "world/level/material/Material.h"
#include "world/level/biome/Biome.h"
#include <cstdio>
#include <cstring>

static const char* typeName(const Tile* t) {
	// Identify by description id / known pointers
	if (t == Tile::tallgrass) return "tallgrass";
	if (t == Tile::portalTile) return "portalTile";
	if (t == Tile::hellSand) return "hellSand";
	if (t == Tile::netherStalk) return "netherStalk";
	if (t == Tile::netherFence) return "netherFence";
	if (t == Tile::mobSpawner) return "mobSpawner";
	if (t == Tile::netherQuartz) return "netherQuartz";
	if (t == Tile::netherrack) return "netherrack";
	if (t == Tile::netherBrick) return "netherBrick";
	if (t == Tile::lightGem) return "lightGem";
	return "other";
}

int main() {
	Material::initMaterials();
	Tile::initTiles();
	Biome::initBiomes();

	int pass = 1;
	printf("[tile] === Nether tile ID integrity ===\n");

	// 1. tallgrass must NOT be clobbered by portalTile (was the ID-31 regression)
	printf("[tile] tallgrass(31) is: %s (id=%d)  [expect tallgrass]\n",
		typeName(Tile::tiles[31]), Tile::tiles[31]->id);
	if (Tile::tiles[31] != Tile::tallgrass) { printf("[tile] FAIL: tallgrass clobbered\n"); pass = 0; }
	else printf("[tile] PASS: tallgrass intact\n");

	// 2. Each new Nether tile must be stored at its declared ID
	struct { const char* name; int id; Tile* ptr; } checks[] = {
		{"portalTile", 90, Tile::portalTile},
		{"hellSand", 88, Tile::hellSand},
		{"netherStalk", 115, Tile::netherStalk},
		{"netherFence", 113, Tile::netherFence},
		{"mobSpawner", 52, Tile::mobSpawner},
		{"netherQuartz", 153, Tile::netherQuartz},
	};
	for (auto& c : checks) {
		if (c.ptr == NULL) { printf("[tile] FAIL: %s is NULL\n", c.name); pass = 0; continue; }
		if (c.ptr->id != c.id) { printf("[tile] FAIL: %s id=%d expected %d\n", c.name, c.ptr->id, c.id); pass = 0; }
		if (Tile::tiles[c.id] != c.ptr) { printf("[tile] FAIL: slots[%d] != %s pointer\n", c.id, c.name); pass = 0; }
		else printf("[tile] PASS: %s stored at id %d\n", c.name, c.id);
	}

	// 3. Cross-check: no two of my Nether pointers share a slot
	Tile* netherPtrs[] = { Tile::portalTile, Tile::hellSand, Tile::netherStalk,
		Tile::netherFence, Tile::mobSpawner, Tile::netherQuartz, Tile::netherrack };
	for (int i = 0; i < 7; i++)
		for (int j = i+1; j < 7; j++)
			if (netherPtrs[i] && netherPtrs[j] && netherPtrs[i]->id == netherPtrs[j]->id) {
				printf("[tile] FAIL: id collision %d\n", netherPtrs[i]->id); pass = 0;
			}

	printf("[tile] RESULT: %s\n", pass ? "PASS - no tile ID collisions, tallgrass intact" : "FAIL");
	return pass ? 0 : 1;
}
