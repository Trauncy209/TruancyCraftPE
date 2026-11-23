#ifndef NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__StructurePiece_H__
#define NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__StructurePiece_H__

// Port of 4jcraft Minecraft.World/StructurePiece — base class for structure pieces.
#include "BoundingBox.h"
#include <list>

class Level;
class Random;
class ChunkPos;

class StructurePiece
{
public:
	BoundingBox *boundingBox;
	int genDepth;
	int orientation;

	StructurePiece(int genDepth);
	virtual ~StructurePiece();

	virtual void addChildren(StructurePiece *startPiece, std::list<StructurePiece *> *pieces, Random *random);
	BoundingBox *getBoundingBox();
	int getGenDepth();
	bool isInChunk(ChunkPos *pos);

	static StructurePiece *findCollisionPiece(std::list<StructurePiece *> *pieces, BoundingBox *box);

	virtual bool postProcess(Level *level, Random *random, BoundingBox *chunkBB) { return true; }

	void placeBlock(Level *level, int block, int data, int x, int y, int z, BoundingBox *chunkBB);
	int getBlock(Level *level, int x, int y, int z, BoundingBox *chunkBB);
	void generateAirBox(Level *level, BoundingBox *chunkBB, int x0, int y0, int z0, int x1, int y1, int z1);
	void generateBox(Level *level, BoundingBox *chunkBB, int x0, int y0, int z0, int x1, int y1, int z1, int edgeTile, int fillTile, bool skipAir);
	void generateBox(Level *level, BoundingBox *chunkBB, BoundingBox *boxBB, int edgeTile, int fillTile, bool skipAir);
	void generateMaybeBox(Level *level, BoundingBox *chunkBB, Random *random, float probability, int x0, int y0, int z0, int x1, int y1, int z1, int edgeTile, int fillTile, bool skipAir);
	void maybeGenerateBlock(Level *level, BoundingBox *chunkBB, Random *random, float probability, int x, int y, int z, int tile, int data);
	void generateUpperHalfSphere(Level *level, BoundingBox *chunkBB, int x0, int y0, int z0, int x1, int y1, int z1, int fillTile, bool skipAir);
	void generateAirColumnUp(Level *level, int x, int startY, int z, BoundingBox *chunkBB);
	void fillColumnDown(Level *level, int tile, int tileData, int x, int startY, int z, BoundingBox *chunkBB);

	int getWorldX(int x, int z);
	int getWorldY(int y);
	int getWorldZ(int x, int z);
	int getOrientationData(int tile, int data);
};

#endif
