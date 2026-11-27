#ifndef NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__HellRandomLevelSource_H__
#define NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__HellRandomLevelSource_H__

//package net.minecraft.world.level.levelgen;

#include "../chunk/ChunkSource.h"
#include "LargeHellCaveFeature.h"
#include "NetherBridgeFeature.h"
#include "synth/PerlinNoise.h"
#include "NetherGenerationPolicy.h"
#include "NetherReferenceTerrain.h"
#include "../../../SharedConstants.h"

#include <map>

class Level;
class LevelChunk;

typedef std::map<std::pair<int,int>, LevelChunk*> NetherChunkMap;

// Nether terrain generator (port of 4jcraft Minecraft.World/HellRandomLevelSource,
// adapted to the TCPE ChunkSource / unsigned-char blocks / float PerlinNoise API).
// Produces a lava floor, netherrack terrain with soul-sand patches and nether
// stalk, carved by LargeHellCaveFeature. The fortress (NetherBridgeFeature) is
// layered in postProcess once that structure framework is ported.
class HellRandomLevelSource: public ChunkSource
{
    static const int CHUNK_HEIGHT = 8;
    static const int CHUNK_WIDTH = 4;

public:
	HellRandomLevelSource(Level* level, long seed, NetherGenerationPolicy policy = NetherGenerationPolicy::LegacyCandidate);
	~HellRandomLevelSource();

	bool hasChunk(int x, int y);
	bool hasChunkNow(int x, int z);
	LevelChunk* create(int x, int z);
	LevelChunk* getChunk(int xOffs, int zOffs);
	void postProcess(ChunkSource* parent, int xt, int zt);

	bool tick();
	bool shouldSave();
	std::string gatherStats();
	bool releaseRetiredChunk(LevelChunk* chunk);

	Biome::MobList getMobsAt(const MobCategory& mobCategory, int x, int y, int z);

private:
	friend struct NativeNetherGenerationProbe;
	friend struct NativeNetherGenerationFinishProbe;
	void prepareHeights(int xOffs, int zOffs, unsigned char* blocks);
	void buildSurfaces(int xOffs, int zOffs, unsigned char* blocks);
	float* getHeights(float* buffer, int x, int y, int z, int xSize, int ySize, int zSize);

	NetherGenerationPolicy generationPolicy;
	ReferenceNether::Terrain* referenceTerrain;
	LargeHellCaveFeature caveFeature;
	NetherBridgeFeature fortressFeature;

	// C++ initializes members in declaration order. Noise consumes random in
	// its constructor, so the seeded generator must exist first.
	Level* level;
	Random random;
	Random pprandom;

	PerlinNoise lperlinNoise1;
	PerlinNoise lperlinNoise2;
	PerlinNoise perlinNoise1;
	PerlinNoise perlinNoise2;
	PerlinNoise perlinNoise3;
	PerlinNoise scaleNoise;
	PerlinNoise depthNoise;

	NetherChunkMap chunkMap;
	// Immutable terrain and source-owned decoration deltas. No feature reads
	// live chunks, so exploration order and saved player edits cannot seed terrain.
	struct Decoration { int x, y, z, tile; };
	std::map<std::pair<int,int>, std::vector<unsigned char> > baseTerrain;
	std::map<std::pair<int,int>, std::vector<Decoration> > decorations;
	bool supportedNetherChunk(int x,int z) const;
	const std::vector<unsigned char>& getBaseTerrain(int x, int z);
	const std::vector<Decoration>& getDecorations(int x, int z);

	float* buffer;
	float* pnr;
	float* ar;
	float* br;
	float* sr;
	float* dr;
	float* fi;
	float* fis;

	float sandBuffer[16 * 16];
	float gravelBuffer[16 * 16];
	float depthBuffer[16 * 16];

	static const int MAX_BUFFER_SIZE = 1024;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__HellRandomLevelSource_H__*/
