#ifndef NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__StructureFeature_H__
#define NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__StructureFeature_H__

// Port of 4jcraft Minecraft.World/StructureFeature — LargeFeature subclass that
// caches structure starts and stamps them during postProcess.
#include "LargeFeature.h"
#include <map>

class StructureStart;
class TilePos;

class StructureFeature : public LargeFeature
{
public:
	enum EFeatureTypes
	{
		eFeature_NetherBridge,
	};

protected:
	std::map<std::pair<int,int>, StructureStart *> cachedStructures;

public:
	virtual ~StructureFeature();

	void addFeature(Level *level, int x, int z, int xOffs, int zOffs, unsigned char *blocks, int blocksSize);

	bool postProcess(Level *level, Random *random, int chunkX, int chunkZ);
	bool isIntersection(int cellX, int cellZ);
	bool isInsideFeature(int cellX, int cellY, int cellZ);

protected:
	virtual bool isFeatureChunk(int x, int z, bool bIsSuperflat) = 0;
	virtual StructureStart *createStructureStart(int x, int z) = 0;
};

#endif
