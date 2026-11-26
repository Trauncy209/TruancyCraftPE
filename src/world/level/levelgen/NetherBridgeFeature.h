#ifndef NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__NetherBridgeFeature_H__
#define NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__NetherBridgeFeature_H__

// Port of 4jcraft Minecraft.World/NetherBridgeFeature — Nether fortress generator.
#include "StructureFeature.h"
#include "StructureStart.h"
#include "../biome/Biome.h"
#include "NetherGenerationPolicy.h"
#include "NetherBridgeRandom.h"

class Random;
class ChunkPos;

class NetherBridgeFeature : public StructureFeature
{
private:
	bool isSpotSelected;
	NetherGenerationPolicy generationPolicy;
	int netherFortressX;
	int netherFortressZ;
	Level *level;
	Biome::MobList bridgeEnemies;

public:
	NetherBridgeFeature();
	virtual ~NetherBridgeFeature();

	void setLevel(Level *l) { level = l; }
	// Set once, before apply; policy is immutable for a live generator.
	void setGenerationPolicy(NetherGenerationPolicy p) { generationPolicy = p; }
	void apply(ChunkSource*,Level*,int,int,unsigned char*,int);
	const Biome::MobList& getBridgeEnemies() const { return bridgeEnemies; }

protected:
	virtual bool isFeatureChunk(int x, int z, bool bIsSuperflat);
	virtual StructureStart *createStructureStart(int x, int z);

private:
	class NetherBridgeStart : public StructureStart
	{
	public:
		NetherBridgeStart(Level *level, Random *random, int chunkX, int chunkZ);
	};
};

#endif
