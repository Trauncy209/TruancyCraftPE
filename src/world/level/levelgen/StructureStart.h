#ifndef NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__StructureStart_H__
#define NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__StructureStart_H__

// Port of 4jcraft Minecraft.World/StructureStart.
#include "BoundingBox.h"
#include <list>

class StructurePiece;
class Level;
class Random;

class StructureStart
{
protected:
	std::list<StructurePiece *> pieces;
	BoundingBox *boundingBox;

	StructureStart();

public:
	~StructureStart();
	BoundingBox *getBoundingBox();
	std::list<StructurePiece *> *getPieces();
	void postProcess(Level *level, Random *random, BoundingBox *chunkBB);

protected:
	void calculateBoundingBox();
	void moveBelowSeaLevel(Level *level, Random *random, int offset);
	void moveInsideHeights(Level *level, Random *random, int lowestAllowed, int highestAllowed);
public:
	bool isValid();
};

#endif
