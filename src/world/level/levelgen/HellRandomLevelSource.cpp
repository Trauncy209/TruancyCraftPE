#include "HellRandomLevelSource.h"

#include "../Level.h"
#include "../LevelSettings.h"
#include "../storage/LevelData.h"
#include "../ChunkPos.h"
#include "../MobSpawner.h"
#include "../biome/Biome.h"
#include "../biome/BiomeSource.h"
#include "../../entity/MobCategory.h"
#include "../chunk/LevelChunk.h"
#include "../tile/Tile.h"
#include "../tile/HeavyTile.h"
#include "feature/FeatureInclude.h"
#include "HellSpringFeature.h"
#include "HellFireFeature.h"
#include "HellPortalFeature.h"
#include "NetherOreFeature.h"
#include "../../../util/Random.h"
#include "../../../util/Mth.h"

#include <string.h>

HellRandomLevelSource::HellRandomLevelSource(Level* level, long seed)
	: level(level),
	random(seed),
	pprandom(seed),
	lperlinNoise1(&random, 16),
	lperlinNoise2(&random, 16),
	perlinNoise1(&random, 8),
	perlinNoise2(&random, 4),
	perlinNoise3(&random, 4),
	scaleNoise(&random, 10),
	depthNoise(&random, 16),
	buffer(new float[MAX_BUFFER_SIZE]),
	pnr(NULL), ar(NULL), br(NULL), sr(NULL), dr(NULL), fi(NULL), fis(NULL)
{
	for (int i = 0; i < 16 * 16; i++) {
		sandBuffer[i] = 0;
		gravelBuffer[i] = 0;
		depthBuffer[i] = 0;
	}
}

HellRandomLevelSource::~HellRandomLevelSource() {
	delete[] buffer;
	delete[] pnr;
	delete[] ar;
	delete[] br;
	delete[] sr;
	delete[] dr;
	delete[] fi;
	delete[] fis;
}

void HellRandomLevelSource::prepareHeights(int xOffs, int zOffs, unsigned char* blocks) {
	int xChunks = 16 / CHUNK_WIDTH;
	int waterHeight = 32;

	int xSize = xChunks + 1;
	int ySize = Level::DEPTH / CHUNK_HEIGHT + 1;
	int zSize = xChunks + 1;
	buffer = getHeights(buffer, xOffs * xChunks, 0, zOffs * xChunks, xSize, ySize, zSize);

	for (int xc = 0; xc < xChunks; xc++) {
		for (int zc = 0; zc < xChunks; zc++) {
			for (int yc = 0; yc < Level::DEPTH / CHUNK_HEIGHT; yc++) {
				float yStep = 1 / (float) CHUNK_HEIGHT;
				float s0 = buffer[((xc + 0) * zSize + (zc + 0)) * ySize + (yc + 0)];
				float s1 = buffer[((xc + 0) * zSize + (zc + 1)) * ySize + (yc + 0)];
				float s2 = buffer[((xc + 1) * zSize + (zc + 0)) * ySize + (yc + 0)];
				float s3 = buffer[((xc + 1) * zSize + (zc + 1)) * ySize + (yc + 0)];

				float s0a = (buffer[((xc + 0) * zSize + (zc + 0)) * ySize + (yc + 1)] - s0) * yStep;
				float s1a = (buffer[((xc + 0) * zSize + (zc + 1)) * ySize + (yc + 1)] - s1) * yStep;
				float s2a = (buffer[((xc + 1) * zSize + (zc + 0)) * ySize + (yc + 1)] - s2) * yStep;
				float s3a = (buffer[((xc + 1) * zSize + (zc + 1)) * ySize + (yc + 1)] - s3) * yStep;

				for (int y = 0; y < CHUNK_HEIGHT; y++) {
					float xStep = 1 / (float) CHUNK_WIDTH;

					float _s0 = s0;
					float _s1 = s1;
					float _s0a = (s2 - s0) * xStep;
					float _s1a = (s3 - s1) * xStep;

					for (int x = 0; x < CHUNK_WIDTH; x++) {
						int offs = (x + xc * CHUNK_WIDTH) << Level::genDepthBitsPlusFour | (0 + zc * CHUNK_WIDTH) << Level::genDepthBits | (yc * CHUNK_HEIGHT + y);
						int step = 1 << Level::genDepthBits;
						float zStep = 1 / (float) CHUNK_WIDTH;

						float val = _s0;
						float vala = (_s1 - _s0) * zStep;
						for (int z = 0; z < CHUNK_WIDTH; z++) {
							int tileId = 0;
							if (yc * CHUNK_HEIGHT + y < waterHeight) {
								tileId = Tile::calmLava->id;
							}
							if (val > 0) {
								tileId = Tile::netherrack->id;
							}

							blocks[offs] = (unsigned char) tileId;
							offs += step;
							val += vala;
						}
						_s0 += _s0a;
						_s1 += _s1a;
					}

					s0 += s0a;
					s1 += s1a;
					s2 += s2a;
					s3 += s3a;
				}
			}
		}
	}
}

void HellRandomLevelSource::buildSurfaces(int xOffs, int zOffs, unsigned char* blocks) {
	int waterHeight = Level::DEPTH - 64;

	float s = 1 / 32.0f;

	perlinNoise2.getRegion(sandBuffer, (float)(xOffs * 16), (float)(zOffs * 16), 0, 16, 16, 1, s, s, 1);
	perlinNoise2.getRegion(gravelBuffer, (float)(xOffs * 16), 109.01340f, (float)(zOffs * 16), 16, 1, 16, s, 1, s);
	perlinNoise3.getRegion(depthBuffer, (float)(xOffs * 16), (float)(zOffs * 16), 0, 16, 16, 1, s * 2, s * 2, s * 2);

	for (int x = 0; x < 16; x++) {
		for (int z = 0; z < 16; z++) {
			bool sand = (sandBuffer[x + z * 16] + random.nextFloat() * 0.2f) > 0;
			bool gravel = (gravelBuffer[x + z * 16] + random.nextFloat() * 0.2f) > 0;
			int runDepth = (int) (depthBuffer[x + z * 16] / 3 + 3 + random.nextFloat() * 0.25f);

			int run = -1;

			char top = (char) Tile::netherrack->id;
			char material = (char) Tile::netherrack->id;

			for (int y = Level::DEPTH - 1; y >= 0; y--) {
				int offs = (z * 16 + x) * Level::DEPTH + y;

				if (y >= Level::DEPTH - 1 - random.nextInt(5) || y <= 0 + random.nextInt(5)) {
					blocks[offs] = (unsigned char) Tile::unbreakable->id;
				} else {
					int old = blocks[offs];

					if (old == 0) {
						run = -1;
					} else if (old == Tile::netherrack->id) {
						if (run == -1) {
							if (runDepth <= 0) {
								top = 0;
								material = (char) Tile::netherrack->id;
							} else if (y >= waterHeight - 4 && y <= waterHeight + 1) {
								top = (char) Tile::netherrack->id;
								material = (char) Tile::netherrack->id;
								if (gravel) top = (char) Tile::gravel->id;
								if (gravel) material = (char) Tile::netherrack->id;
								if (sand) {
									if (random.nextInt(16) == 0) {
										// nether stalk on top of the sand
										top = (char) Tile::netherStalk->id;
										int ny = y + 1;
										if (ny > Level::DEPTH - 1) ny = Level::DEPTH - 1;
										runDepth += 1;
										blocks[(z * 16 + x) * Level::DEPTH + ny] = (unsigned char) top;
									} else {
										top = (char) Tile::hellSand->id;
									}
									if (sand) material = (char) Tile::hellSand->id;
								}
							}

							if (y < waterHeight && top == 0) top = (char) Tile::calmLava->id;

							run = runDepth;
							if (y >= waterHeight - 1 || sand) blocks[offs] = (unsigned char) top;
							else blocks[offs] = (unsigned char) material;
						} else if (run > 0) {
							run--;
							blocks[offs] = (unsigned char) material;
						}
					}
				}
			}
		}
	}
}

LevelChunk* HellRandomLevelSource::create(int x, int z) {
	return getChunk(x, z);
}

LevelChunk* HellRandomLevelSource::getChunk(int xOffs, int zOffs) {
	int hashedPos = ChunkPos::hashCode(xOffs, zOffs);

	ChunkMap::iterator it = chunkMap.find(hashedPos);
	if (it != chunkMap.end())
		return it->second;

	random.setSeed((long)(xOffs * 341873128712L + zOffs * 132897987541L));

	unsigned char* blocks = new unsigned char[LevelChunk::ChunkBlockCount];
	memset(blocks, 0, LevelChunk::ChunkBlockCount);

	prepareHeights(xOffs, zOffs, blocks);
	buildSurfaces(xOffs, zOffs, blocks);

	caveFeature.apply(this, level, xOffs, zOffs, blocks, LevelChunk::ChunkBlockCount);

	LevelChunk* levelChunk = new LevelChunk(level, blocks, xOffs, zOffs);
	chunkMap.insert(std::make_pair(hashedPos, levelChunk));
	levelChunk->recalcHeightmap();

	return levelChunk;
}

void HellRandomLevelSource::postProcess(ChunkSource* parent, int xt, int zt) {
	level->isGeneratingTerrain = true;
	HeavyTile::instaFall = true;
	int xo = xt * 16;
	int zo = zt * 16;

	pprandom.setSeed(level->getSeed());
	long xScale = pprandom.nextLong() / 2 * 2 + 1;
	long zScale = pprandom.nextLong() / 2 * 2 + 1;
	pprandom.setSeed(((xt * xScale) + (zt * zScale)) ^ level->getSeed());

	// Nether springs: lava (HellSpringFeature — requires netherrack above/below + 4 netherrack sides)
	for (int i = 0; i < 8; i++) {
		int x = xo + pprandom.nextInt(16) + 8;
		int y = pprandom.nextInt(Level::DEPTH - 8) + 4;
		int z = zo + pprandom.nextInt(16) + 8;
		HellSpringFeature feature(Tile::calmLava->id);
		feature.place(level, &pprandom, x, y, z);
	}

	// Nether fire patches (HellFireFeature — 64 random fire blocks on netherrack surfaces)
	int fireCount = pprandom.nextInt(pprandom.nextInt(10) + 1) + 1;
	for (int i = 0; i < fireCount; i++) {
		int x = xo + pprandom.nextInt(16) + 8;
		int y = pprandom.nextInt(Level::DEPTH - 8) + 4;
		int z = zo + pprandom.nextInt(16) + 8;
		HellFireFeature feature;
		feature.place(level, &pprandom, x, y, z);
	}

	// Glowstone veins in Nether (HellPortalFeature — downward-growing glowstone from ceiling)
	int gemCount = pprandom.nextInt(pprandom.nextInt(10) + 1);
	for (int i = 0; i < gemCount; i++) {
		int x = xo + pprandom.nextInt(16) + 8;
		int y = pprandom.nextInt(Level::DEPTH - 8) + 4;
		int z = zo + pprandom.nextInt(16) + 8;
		HellPortalFeature feature;
		feature.place(level, &pprandom, x, y, z);
	}

	// Nether mushrooms (mushroom1 red, mushroom2 brown) — 50% chance each
	if (pprandom.nextInt(1) == 0) {
		int x = xo + pprandom.nextInt(16) + 8;
		int y = pprandom.nextInt(Level::DEPTH);
		int z = zo + pprandom.nextInt(16) + 8;
		FlowerFeature feature(Tile::mushroom1->id);
		feature.place(level, &pprandom, x, y, z);
	}
	if (pprandom.nextInt(1) == 0) {
		int x = xo + pprandom.nextInt(16) + 8;
		int y = pprandom.nextInt(Level::DEPTH);
		int z = zo + pprandom.nextInt(16) + 8;
		FlowerFeature feature(Tile::mushroom2->id);
		feature.place(level, &pprandom, x, y, z);
	}

	// Nether quartz ore (16 veins of 13 per chunk, replacing netherrack)
	NetherOreFeature quartzFeature(Tile::netherQuartz->id, 13);
	for (int i = 0; i < 16; i++) {
		int x = xo + pprandom.nextInt(16);
		int y = pprandom.nextInt(Level::DEPTH - 20) + 10;
		int z = zo + pprandom.nextInt(16);
		quartzFeature.place(level, &pprandom, x, y, z);
	}

	// Nether fortress (NetherBridgeFeature) — the signature Nether structure
	// apply() populates cachedStructures by scanning the 8-chunk radius;
	// postProcess() then stamps blocks for any structure intersecting this chunk.
	fortressFeature.setLevel(level);
	fortressFeature.apply(this, level, xt, zt, NULL, 0);
	fortressFeature.postProcess(level, &pprandom, xt, zt);

	HeavyTile::instaFall = false;
	level->isGeneratingTerrain = false;
}

bool HellRandomLevelSource::hasChunk(int x, int y) {
	return true;
}

bool HellRandomLevelSource::hasChunkNow(int x, int z) {
	return chunkMap.find(ChunkPos::hashCode(x, z)) != chunkMap.end();
}

bool HellRandomLevelSource::tick() {
	return false;
}

bool HellRandomLevelSource::shouldSave() {
	return true;
}

std::string HellRandomLevelSource::gatherStats() {
	return "HellRandomLevelSource";
}

Biome::MobList HellRandomLevelSource::getMobsAt(const MobCategory& mobCategory, int x, int y, int z) {
	// 4jcraft: if inside the Nether fortress, return fortress-specific enemies (Blaze/PigZombie/LavaSlime)
	if (mobCategory.getBaseClassId() == MobCategory::monster.getBaseClassId() && fortressFeature.isInsideFeature(x, y, z)) {
		return fortressFeature.getBridgeEnemies();
	}

	BiomeSource* biomeSource = level->getBiomeSource();
	if (biomeSource == NULL) {
		return Biome::MobList();
	}
	Biome* biome = biomeSource->getBiome(x, z);
	if (biome == NULL) {
		return Biome::MobList();
	}
	return biome->getMobs(mobCategory);
}

float* HellRandomLevelSource::getHeights(float* buffer, int x, int y, int z, int xSize, int ySize, int zSize) {
	const int size = xSize * ySize * zSize;
	if (size > MAX_BUFFER_SIZE) {
		LOGI("HellRandomLevelSource::getHeights: TOO LARGE BUFFER REQUESTED: %d (max %d)\n", size, MAX_BUFFER_SIZE);
	}

	float s = 1 * 684.412f;
	float hs = 1 * 684.412f * 3;

	sr = scaleNoise.getRegion(sr, x, z, xSize, zSize, 1.0f, 1.0f, 1.0f);
	dr = depthNoise.getRegion(dr, x, z, xSize, zSize, 100.0f, 100.0f, 1.0f);

	pnr = perlinNoise1.getRegion(pnr, (float)x, (float)y, (float)z, xSize, ySize, zSize, s / 80.0f, hs / 60.0f, s / 80.0f);
	ar = lperlinNoise1.getRegion(ar, (float)x, (float)y, (float)z, xSize, ySize, zSize, s, hs, s);
	br = lperlinNoise2.getRegion(br, (float)x, (float)y, (float)z, xSize, ySize, zSize, s, hs, s);

	int p = 0;
	int pp = 0;

	// Pre-compute per-row y offsets (port of the 4jcraft yoffs table).
	float* yoffs = new float[ySize];
	for (int yy = 0; yy < ySize; yy++) {
		yoffs[yy] = cos(yy * Mth::PI * 6 / (double) ySize) * 2;

		double dd = yy;
		if (yy > ySize / 2) {
			dd = (ySize - 1) - yy;
		}
		if (dd < 4) {
			dd = 4 - dd;
			yoffs[yy] -= (float)(dd * dd * dd * 10);
		}
	}

	for (int xx = 0; xx < xSize; xx++) {
		for (int zz = 0; zz < zSize; zz++) {
			float scale = ((sr[pp] + 256.0f) / 512.0f);
			if (scale > 1) scale = 1;

			float floating = 0;

			float depth = (dr[pp] / 8000.0f);
			if (depth < 0) depth = -depth;
			depth = depth * 3.0f - 3.0f;

			if (depth < 0) {
				depth = depth / 2;
				if (depth < -1) depth = -1;
				depth = depth / 1.4f;
				depth /= 2;
				scale = 0;
			} else {
				if (depth > 1) depth = 1;
				depth = depth / 6;
			}
			scale = (scale) + 0.5f;
			depth = depth * ySize / 16;
			pp++;

			for (int yy = 0; yy < ySize; yy++) {
				float val = 0;

				float yOffs = yoffs[yy];

				float bb = ar[p] / 512.0f;
				float cc = br[p] / 512.0f;

				float v = (pnr[p] / 10.0f + 1.0f) / 2.0f;
				if (v < 0) val = bb;
				else if (v > 1) val = cc;
				else val = bb + (cc - bb) * v;
				val -= yOffs;

				if (yy > ySize - 4) {
					float slide = (yy - (ySize - 4)) / (4 - 1.0f);
					val = val * (1 - slide) + -10 * slide;
				}

				if (yy < floating) {
					float slide = (floating - yy) / (4);
					if (slide < 0) slide = 0;
					if (slide > 1) slide = 1;
					val = val * (1 - slide) + -10 * slide;
				}

				buffer[p] = val;
				p++;
			}
		}
	}

	delete[] yoffs;
	return buffer;
}
