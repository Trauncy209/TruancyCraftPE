#include "StructureFeature.h"
#include "StructureStart.h"
#include "StructurePiece.h"
#include "../ChunkPos.h"
#include "../Level.h"
#include "../../../util/Random.h"

StructureFeature::~StructureFeature()
{
	for (std::map<std::pair<int,int>, StructureStart *>::iterator it = cachedStructures.begin(); it != cachedStructures.end(); it++)
	{
		delete it->second;
	}
}

void StructureFeature::addFeature(Level *level, int x, int z, int xOffs, int zOffs, unsigned char *blocks, int blocksSize)
{
	const auto key = std::make_pair(x,z);
	if (cachedStructures.find(key) != cachedStructures.end())
	{
		return;
	}

	random.nextInt();
	if (isFeatureChunk(x, z, false))
	{
		StructureStart *start = createStructureStart(x, z);
		cachedStructures[key] = start;
	}
}

bool StructureFeature::postProcess(Level *level, Random *random, int chunkX, int chunkZ)
{
	int cx = chunkX * 16;
	int cz = chunkZ * 16;

	bool intersection = false;
	for (std::map<std::pair<int,int>, StructureStart *>::iterator it = cachedStructures.begin(); it != cachedStructures.end(); it++)
	{
		StructureStart *structureStart = it->second;
		if (structureStart->isValid())
		{
			if (structureStart->getBoundingBox()->intersects(cx, cz, cx + 15, cz + 15))
			{
				BoundingBox *bb = new BoundingBox(cx, cz, cx + 15, cz + 15);
				structureStart->postProcess(level, random, bb);
				delete bb;
				intersection = true;
			}
		}
	}
	return intersection;
}

bool StructureFeature::isIntersection(int cellX, int cellZ)
{
	for (std::map<std::pair<int,int>, StructureStart *>::iterator it = cachedStructures.begin(); it != cachedStructures.end(); it++)
	{
		StructureStart *structureStart = it->second;
		if (structureStart->isValid())
		{
			if (structureStart->getBoundingBox()->intersects(cellX, cellZ, cellX, cellZ))
			{
				std::list<StructurePiece *> *pieces = structureStart->getPieces();
				for (std::list<StructurePiece *>::iterator it2 = pieces->begin(); it2 != pieces->end(); it2++)
				{
					if ((*it2)->getBoundingBox()->intersects(cellX, cellZ, cellX, cellZ))
					{
						return true;
					}
				}
			}
		}
	}
	return false;
}

bool StructureFeature::isInsideFeature(int cellX, int cellY, int cellZ)
{
	for (std::map<std::pair<int,int>, StructureStart *>::iterator it = cachedStructures.begin(); it != cachedStructures.end(); it++)
	{
		StructureStart *p = it->second;
		if (p->isValid())
		{
			if (p->getBoundingBox()->intersects(cellX, cellZ, cellX, cellZ))
			{
				std::list<StructurePiece *> *pieces = p->getPieces();
				for (std::list<StructurePiece *>::iterator it2 = pieces->begin(); it2 != pieces->end(); it2++)
				{
					if ((*it2)->getBoundingBox()->isInside(cellX, cellY, cellZ))
					{
						return true;
					}
				}
			}
		}
	}
	return false;
}
