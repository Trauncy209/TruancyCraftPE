// Standalone Nether generation test.
// Builds a Level with the Nether dimension, generates chunks, and reads the
// blocks back INDEPENDENTLY (via the chunk block buffer) to prove real Nether
// terrain (netherrack / lava / soul-sand / stalk / carved air) is produced.
// This is the decisive "does it actually work" check, not just "does it link".
#include "world/level/Level.h"
#include "world/level/LevelSettings.h"
#include "world/level/LevelConstants.h"
#include "world/level/dimension/Dimension.h"
#include "world/level/dimension/HellDimension.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/chunk/LevelChunk.h"
#include "world/level/chunk/ChunkSource.h"
#include "world/level/tile/Tile.h"
#include "world/level/material/Material.h"
#include "world/level/biome/Biome.h"
#include "world/level/storage/LevelData.h"

#include <cstdio>
#include <cstring>
#include <map>

int main(int argc, char** argv) {
	long seed = 123456789L;
	if (argc > 1) seed = atol(argv[1]);

	// 1. Init the static registries in the correct order (mirrors NinecraftApp).
	Material::initMaterials();
	Tile::initTiles();
	Biome::initBiomes();

	printf("[test] registries initialised. netherrack id=%d, calmLava id=%d, hellSand id=%d, netherStalk id=%d, unbreakable id=%d\n",
		Tile::netherrack->id, Tile::calmLava->id, Tile::hellSand->id, Tile::netherStalk->id, Tile::unbreakable->id);

	// 2. Build a Level with the Nether dimension.
	MemoryLevelStorage storage;
	LevelSettings settings(seed, GameType::Creative);
	Dimension* hell = new HellDimension();

	Level* level = new Level(&storage, "nethertest", settings, (int)LGV_ORIGINAL, hell);

	printf("[test] Level created. dimension id=%d, hasCeiling=%d, biome name=%s\n",
		level->dimension->id, (int)level->dimension->hasCeiling,
		level->dimension->biomeSource ? "set" : "NULL");

	// 3. Generate a 5x5 grid of chunks around origin (independent read-back via chunk buffers).
	int netherrack = 0, lava = 0, sand = 0, stalk = 0, air = 0, unbreakable = 0, other = 0;
	int chunksGenerated = 0;
	// ChunkCache::fits() only accepts x,z >= 0 for LGV_ORIGINAL worlds, so use a
	// non-negative grid (negative coords return the NULL-blocks emptyChunk).
	const int CX = 0, CZ = 0, N = 5;

	long t0 = clock();
	// Phase 1: generate all chunks (terrain only)
	for (int cx = CX; cx < CX + N; cx++) {
	for (int cz = CZ; cz < CZ + N; cz++) {
		printf("[test] generating chunk (%d,%d)...\n", cx, cz); fflush(stdout);
		long tg = clock();
		LevelChunk* chunk = level->getChunk(cx, cz);
		if (!chunk) { printf("[test] FAIL: getChunk(%d,%d) returned NULL\n", cx, cz); return 1; }
		printf("[test]   chunk (%d,%d) ready in %.1fs\n", cx, cz, (double)(clock() - tg) / CLOCKS_PER_SEC); fflush(stdout);
		chunksGenerated++;
	}
	}

	// Phase 2: call postProcess for each chunk (this is where the fortress stamps blocks).
	// In the real game, ChunkCache::getChunk triggers postProcess once neighbors exist.
	// We replicate that here by calling the chunk source's postProcess directly.
	printf("[test] post-processing %d chunks (fortress stamping)...\n", chunksGenerated); fflush(stdout);
	{
		ChunkSource* src = level->getChunkSource();
		for (int cx = CX; cx < CX + N; cx++) {
		for (int cz = CZ; cz < CZ + N; cz++) {
			src->postProcess(src, cx, cz);
		}
		}
	}
	printf("[test] post-processing done.\n"); fflush(stdout);

	// Phase 3: read back blocks
	for (int cx = CX; cx < CX + N; cx++) {
	for (int cz = CZ; cz < CZ + N; cz++) {
		LevelChunk* chunk = level->getChunk(cx, cz);
		if (!chunk) continue;

			unsigned char* blocks = chunk->getBlockData();
			// Independent read: scan the raw chunk block buffer (16x128x16), not the generator.
			for (int y = 0; y < 128; y++) {
				for (int z = 0; z < 16; z++) {
					for (int x = 0; x < 16; x++) {
						int t = blocks[(x << 11) | (z << 7) | y];
						if (t == Tile::netherrack->id) netherrack++;
						else if (t == Tile::calmLava->id || t == Tile::lava->id) lava++;
						else if (t == Tile::hellSand->id) sand++;
						else if (t == Tile::netherStalk->id) stalk++;
						else if (t == 0) air++;
						else if (t == Tile::unbreakable->id) unbreakable++;
						else other++;
					}
				}
			}
		}
	}

	int total = netherrack + lava + sand + stalk + air + unbreakable + other;
	printf("\n[test] === INDEPENDENT BLOCK READ-BACK over %d chunks (%d blocks) ===\n", chunksGenerated, total);
	printf("[test]   netherrack : %d (%.1f%%)\n", netherrack, 100.0 * netherrack / total);
	printf("[test]   lava       : %d (%.1f%%)\n", lava, 100.0 * lava / total);
	printf("[test]   soul-sand  : %d (%.1f%%)\n", sand, 100.0 * sand / total);
	printf("[test]   netherstalk: %d\n", stalk);
	printf("[test]   air(caves) : %d (%.1f%%)\n", air, 100.0 * air / total);
	printf("[test]   unbreakable: %d (%.1f%%)\n", unbreakable, 100.0 * unbreakable / total);
	printf("[test]   other      : %d (%.1f%%)\n", other, 100.0 * other / total);

	// 4. Pass/fail assertions: a real Nether must have netherrack as the dominant
	//    solid, a lava floor, carved cave air, and bedrock caps.
	bool pass = true;
	if (netherrack < total / 4) { printf("[test] FAIL: too little netherrack\n"); pass = false; }
	if (lava == 0)               { printf("[test] FAIL: no lava at all\n"); pass = false; }
	if (air < total / 20)      { printf("[test] FAIL: no carved cave air\n"); pass = false; }
	if (unbreakable < 1000)    { printf("[test] FAIL: no bedrock caps\n"); pass = false; }

	printf("\n[test] RESULT: %s\n", pass ? "PASS - real Nether terrain generated" : "FAIL");
	return pass ? 0 : 2;
}
