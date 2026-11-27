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
#include "NetherReferencePopulation.h"
#include "NetherFiniteNativeWorld.h"
#include "../../../util/Mth.h"

#include <string.h>
#include <stdint.h>
#include <algorithm>
#include <stdexcept>

namespace {
// Scratch terrain has an explicit finite domain; no Level cache access, wrapping,
// callbacks, lighting or random state from an already explored chunk.
struct NetherFeatureRegion {
    int x0, z0;
    bool infinite;
    std::vector<unsigned char> blocks;
    NetherFeatureRegion(int x, int z, bool unlimited) : x0(x), z0(z), infinite(unlimited), blocks(48*48*Level::DEPTH, 7) {}
    bool contains(int x, int y, int z) const {
        return (infinite || (x >= 0 && z >= 0 && x < LEVEL_WIDTH && z < LEVEL_DEPTH)) &&
            x >= x0 && x < x0+48 && z >= z0 && z < z0+48 && y > 0 && y < Level::DEPTH-1;
    }
    int index(int x,int y,int z) const { return ((x-x0)*48+(z-z0))*Level::DEPTH+y; }
    int getTile(int x,int y,int z) const { return contains(x,y,z) ? blocks[index(x,y,z)] : 7; }
    bool isEmptyTile(int x,int y,int z) const { return getTile(x,y,z)==0; }
    bool setTile(int x,int y,int z,int tile) {
        if (!contains(x,y,z)) return false;
        blocks[index(x,y,z)]=(unsigned char)tile; return true;
    }
    bool setTileNoUpdate(int x,int y,int z,int tile) { return setTile(x,y,z,tile); }
    int getHeightmap(int x,int z) const {
        for(int y=Level::DEPTH-2;y>0;--y) if(getTile(x,y,z)!=0) return y+1;
        return 0;
    }
    bool canMushroomSurvive(int x,int y,int z) const {
        if(!contains(x,y,z) || !Tile::solid[getTile(x,y-1,z)]) return false;
        // No skylight in this profile. Only emission >=13 can invalidate the
        // reference mushroom test; inspect short light paths through scratch air.
        struct LightPos {int x,y,z,d;};
        std::vector<LightPos> queue(1,LightPos{x,y,z,0});
        const int dx[]={-1,1,0,0,0,0},dy[]={0,0,-1,1,0,0},dz[]={0,0,0,0,-1,1};
        for(size_t i=0;i<queue.size();++i) {
            LightPos p=queue[i]; int tile=getTile(p.x,p.y,p.z);
            if(Tile::lightEmission[tile]-p.d>=13) return false;
            if(p.d>=2 || Tile::lightBlock[tile]>1) continue;
            for(int j=0;j<6;++j) queue.push_back(LightPos{p.x+dx[j],p.y+dy[j],p.z+dz[j],p.d+1});
        }
        return true;
    }
};
// Unsigned arithmetic deliberately specifies modulo-2^64 seed mixing.
long netherChunkSeed(long seed, int x, int z) {
    return (long)(uint64_t(seed) ^ (uint64_t(int64_t(x))*UINT64_C(341873128712)) ^
        (uint64_t(int64_t(z))*UINT64_C(132897987541)));
}
}

bool HellRandomLevelSource::supportedNetherChunk(int x,int z) const {
    if(level->getLevelData()->getGeneratorVersion()==LGV_INFINITE)
        return x>=-Level::MAX_LEVEL_SIZE/16 && z>=-Level::MAX_LEVEL_SIZE/16 && x<Level::MAX_LEVEL_SIZE/16 && z<Level::MAX_LEVEL_SIZE/16;
    return x>=0 && z>=0 && x<CHUNK_CACHE_WIDTH && z<CHUNK_CACHE_WIDTH;
}

HellRandomLevelSource::HellRandomLevelSource(Level* level, long seed, NetherGenerationPolicy policy)
	: generationPolicy(policy), referenceTerrain(policy == NetherGenerationPolicy::ReferenceFiniteV1 ? new ReferenceNether::Terrain(seed,level->getLevelData()->getGeneratorVersion()==LGV_INFINITE) : NULL), level(level),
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
	fortressFeature.setGenerationPolicy(policy);
	for (int i = 0; i < 16 * 16; i++) {
		sandBuffer[i] = 0;
		gravelBuffer[i] = 0;
		depthBuffer[i] = 0;
	}
}

HellRandomLevelSource::~HellRandomLevelSource() {
	delete referenceTerrain;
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
			bool sand = (sandBuffer[x * 16 + z] + random.nextFloat() * 0.2f) > 0;
			bool gravel = (gravelBuffer[x * 16 + z] + random.nextFloat() * 0.2f) > 0;
			int runDepth = (int) (depthBuffer[x * 16 + z] / 3 + 3 + random.nextFloat() * 0.25f);

			int run = -1;

			char top = (char) Tile::netherrack->id;
			char material = (char) Tile::netherrack->id;

			for (int y = Level::DEPTH - 1; y >= 0; y--) {
				int offs = (x * 16 + z) * Level::DEPTH + y;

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
									// Wart belongs to cultivated fortress beds, never replaces
									// its own soul-sand support in natural terrain.
									top = (char) Tile::hellSand->id;
									material = (char) Tile::hellSand->id;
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
	if (!supportedNetherChunk(xOffs,zOffs)) return NULL;
	const auto hashedPos = std::make_pair(xOffs,zOffs);

	NetherChunkMap::iterator it = chunkMap.find(hashedPos);
	if (it != chunkMap.end()) return it->second;
	const std::vector<unsigned char>& base = getBaseTerrain(xOffs,zOffs);
	unsigned char* blocks = new unsigned char[LevelChunk::ChunkBlockCount];
	memcpy(blocks, &base[0], LevelChunk::ChunkBlockCount);
	// Each source feature is simulated once on immutable terrain. Merge its
	// complete cross-boundary delta in canonical order, into this chunk only.
	if(generationPolicy != NetherGenerationPolicy::ReferenceFiniteV1)
	for (int sx=xOffs-1;sx<=xOffs+1;++sx) for(int sz=zOffs-1;sz<=zOffs+1;++sz) {
		if (!supportedNetherChunk(sx,sz)) continue;
		const std::vector<Decoration>& ds=getDecorations(sx,sz);
		for(size_t i=0;i<ds.size();++i) {
			const Decoration& d=ds[i];
			if (Mth::floor(d.x/16.f)==xOffs && Mth::floor(d.z/16.f)==zOffs)
				blocks[((d.x&15)*16+(d.z&15))*Level::DEPTH+d.y]=(unsigned char)d.tile;
		}
	}

	LevelChunk* levelChunk = new LevelChunk(level, blocks, xOffs, zOffs);
	chunkMap.insert(std::make_pair(hashedPos, levelChunk));
	levelChunk->recalcHeightmap();

	return levelChunk;
}

const std::vector<unsigned char>& HellRandomLevelSource::getBaseTerrain(int x,int z) {
	const auto key=std::make_pair(x,z);
	auto it=baseTerrain.find(key);
	if(it!=baseTerrain.end()) return it->second;
	if(baseTerrain.size()>=2048)baseTerrain.erase(baseTerrain.begin());
	std::vector<unsigned char>& blocks=baseTerrain[key];
	blocks.resize(LevelChunk::ChunkBlockCount,0);
	if(referenceTerrain) {
		referenceTerrain->generate(x,z,&blocks[0]);
		ReferenceNether::Caves caves;
		caves.apply(level->getSeed(),x-8,z-8,&blocks[0]);
	} else {
		random.setSeed(netherChunkSeed(level->getSeed(),x,z));
		prepareHeights(x,z,&blocks[0]);
		buildSurfaces(x,z,&blocks[0]);
		caveFeature.apply(this,level,x,z,&blocks[0],blocks.size());
	}
	return blocks;
}

const std::vector<HellRandomLevelSource::Decoration>& HellRandomLevelSource::getDecorations(int xt,int zt) {
	const auto key=std::make_pair(xt,zt);
	auto found=decorations.find(key);
	if(found!=decorations.end()) return found->second;
	NetherFeatureRegion region((xt-1)*16,(zt-1)*16,level->getLevelData()->getGeneratorVersion()==LGV_INFINITE);
	for(int cx=xt-1;cx<=xt+1;++cx) for(int cz=zt-1;cz<=zt+1;++cz) {
		if(!supportedNetherChunk(cx,cz)) continue;
		const std::vector<unsigned char>& base=getBaseTerrain(cx,cz);
		for(int x=0;x<16;++x) for(int z=0;z<16;++z)
			memcpy(&region.blocks[region.index(cx*16+x,0,cz*16+z)],
				&base[(x*16+z)*Level::DEPTH],Level::DEPTH);
	}
	const std::vector<unsigned char> before=region.blocks;
	int xo = xt * 16;
	int zo = zt * 16;
	if(generationPolicy == NetherGenerationPolicy::ReferenceFiniteV1) {
		throw std::logic_error("profile1 decorations must execute live postProcess");
		ReferenceNether::Random rng;
		ReferenceNether::seedPopulation(rng,level->getSeed(),xt-8,zt-8);
		ReferenceNether::populate(&region,&rng,xo,zo);
	} else {
	pprandom.setSeed(netherChunkSeed(level->getSeed(),xt,zt));

	// Nether springs: lava (HellSpringFeature — requires netherrack above/below + 4 netherrack sides)
	for (int i = 0; i < 8; i++) {
		int x = xo + pprandom.nextInt(16) + 8;
		int y = pprandom.nextInt(Level::DEPTH - 8) + 4;
		int z = zo + pprandom.nextInt(16) + 8;
		HellSpringFeature feature(Tile::calmLava->id);
		feature.placeIn(&region, &pprandom, x, y, z);
	}

	// Nether fire patches (HellFireFeature — 64 random fire blocks on netherrack surfaces)
	int fireCount = pprandom.nextInt(pprandom.nextInt(10) + 1) + 1;
	for (int i = 0; i < fireCount; i++) {
		int x = xo + pprandom.nextInt(16) + 8;
		int y = pprandom.nextInt(Level::DEPTH - 8) + 4;
		int z = zo + pprandom.nextInt(16) + 8;
		HellFireFeature feature;
		feature.placeIn(&region, &pprandom, x, y, z);
	}

	// Glowstone veins in Nether (HellPortalFeature — downward-growing glowstone from ceiling)
	int gemCount = pprandom.nextInt(pprandom.nextInt(10) + 1);
	for (int i = 0; i < gemCount; i++) {
		int x = xo + pprandom.nextInt(16) + 8;
		int y = pprandom.nextInt(Level::DEPTH - 8) + 4;
		int z = zo + pprandom.nextInt(16) + 8;
		HellPortalFeature feature;
		feature.placeIn(&region, &pprandom, x, y, z);
	}

	// Mushroom scatter, using the same bounded scratch terrain as resources.
	for(int kind=0;kind<2;++kind) if(pprandom.nextInt(2)==0) {
		int x=xo+pprandom.nextInt(16)+8, y=pprandom.nextInt(Level::DEPTH), z=zo+pprandom.nextInt(16)+8;
		for(int i=0;i<64;++i) {
			int xx=x+pprandom.nextInt(8)-pprandom.nextInt(8);
			int yy=y+pprandom.nextInt(4)-pprandom.nextInt(4);
			int zz=z+pprandom.nextInt(8)-pprandom.nextInt(8);
			int below=region.getTile(xx,yy-1,zz);
			if(region.isEmptyTile(xx,yy,zz) && (below==Tile::netherrack->id || below==Tile::hellSand->id))
				region.setTile(xx,yy,zz,kind?Tile::mushroom2->id:Tile::mushroom1->id);
		}
	}

	// Nether quartz ore (16 veins of 13 per chunk, replacing netherrack)
	NetherOreFeature quartzFeature(Tile::netherQuartz->id, 13);
	for (int i = 0; i < 16; i++) {
		int x = xo + pprandom.nextInt(16);
		int y = pprandom.nextInt(Level::DEPTH - 20) + 10;
		int z = zo + pprandom.nextInt(16);
		quartzFeature.placeIn(&region, &pprandom, x, y, z);
	}
	} // legacy population

	if(decorations.size()>=1024)decorations.erase(decorations.begin());
	std::vector<Decoration>& result=decorations[key];
	for(int x=region.x0;x<region.x0+48;++x) for(int z=region.z0;z<region.z0+48;++z)
		for(int y=1;y<Level::DEPTH-1;++y) if(region.contains(x,y,z)) {
			int i=region.index(x,y,z);
			if(region.blocks[i]!=before[i]) result.push_back(Decoration{x,y,z,region.blocks[i]});
		}
	return result;
}

// Replaces HellRandomLevelSource::postProcess verbatim (see stage_replacements.py).
void HellRandomLevelSource::postProcess(ChunkSource* parent, int xt, int zt) {
    if(!supportedNetherChunk(xt,zt)) return;
    struct Flags {
        Level* level;bool generating,fall;
        Flags(Level* p):level(p),generating(p->isGeneratingTerrain),fall(HeavyTile::instaFall) {level->isGeneratingTerrain=true;HeavyTile::instaFall=true;}
        ~Flags() {HeavyTile::instaFall=fall;level->isGeneratingTerrain=generating;}
    } flags(level);
    fortressFeature.setLevel(level);
    fortressFeature.apply(this,level,xt,zt,NULL,0);
    if(generationPolicy==NetherGenerationPolicy::ReferenceFiniteV1) {
        ReferenceNether::NativeFinitePopulationWorld world(level);
        ReferenceNether::Random r;
        ReferenceNether::postProcessFinite(&world,&r,level->getSeed(),xt,zt,
            [this](ReferenceNether::Random* stream,int x,int z) {
                NetherBridgeRandomScope scope(stream);
                fortressFeature.postProcess(level,&pprandom,x,z);
            });
        return;
    }
    // Saved profile0 path: exactly the former fortress-only postProcess. Its
    // scratch population remains in getChunk and is deliberately not replayed.
    pprandom.setSeed(netherChunkSeed(level->getSeed(),xt,zt));
    ReferenceNether::Random referenceRandom;
    ReferenceNether::seedPopulation(referenceRandom,level->getSeed(),xt-8,zt-8);
    NetherBridgeRandomScope referenceScope(NULL);
    fortressFeature.postProcess(level,&pprandom,xt,zt);
}


bool HellRandomLevelSource::hasChunk(int x, int z) {
	return supportedNetherChunk(x,z);
}

bool HellRandomLevelSource::hasChunkNow(int x, int z) {
	return supportedNetherChunk(x,z) && chunkMap.find(std::make_pair(x,z)) != chunkMap.end();
}

bool HellRandomLevelSource::releaseRetiredChunk(LevelChunk* chunk) {
    if(!chunk)return false;
    const auto key=std::make_pair(chunk->x,chunk->z);
    auto found=chunkMap.find(key);
    if(found!=chunkMap.end()&&found->second==chunk)chunkMap.erase(found);
    baseTerrain.erase(key);decorations.erase(key);
    return true;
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
	if(!supportedNetherChunk(Mth::floor(x/16.f),Mth::floor(z/16.f)) || y<=0 || y>=Level::DEPTH-1) return Biome::MobList();
	fortressFeature.setLevel(level);
	fortressFeature.apply(this,level,Mth::floor(x/16.f),Mth::floor(z/16.f),NULL,0);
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
