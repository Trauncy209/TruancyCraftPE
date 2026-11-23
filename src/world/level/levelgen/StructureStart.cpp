#include "StructureStart.h"
#include "StructurePiece.h"
#include "../Level.h"
#include "../../../util/Random.h"

StructureStart::StructureStart()
{
	boundingBox = NULL;
}

StructureStart::~StructureStart()
{
	for (std::list<StructurePiece *>::iterator it = pieces.begin(); it != pieces.end(); it++)
	{
		delete (*it);
	}
	delete boundingBox;
}

BoundingBox *StructureStart::getBoundingBox() { return boundingBox; }
std::list<StructurePiece *> *StructureStart::getPieces() { return &pieces; }

void StructureStart::postProcess(Level *level, Random *random, BoundingBox *chunkBB)
{
	std::list<StructurePiece *>::iterator it = pieces.begin();
	while (it != pieces.end())
	{
		if ((*it)->getBoundingBox()->intersects(chunkBB) && !(*it)->postProcess(level, random, chunkBB))
		{
			it = pieces.erase(it);
		}
		else
		{
			it++;
		}
	}
}

void StructureStart::calculateBoundingBox()
{
	boundingBox = BoundingBox::getUnknownBox();
	for (std::list<StructurePiece *>::iterator it = pieces.begin(); it != pieces.end(); it++)
	{
		boundingBox->expand((*it)->getBoundingBox());
	}
}

void StructureStart::moveBelowSeaLevel(Level *level, Random *random, int offset)
{
	const int MAX_Y = 60 - offset;
	int y1Pos = boundingBox->getYSpan() + 1;
	if (y1Pos < MAX_Y)
	{
		y1Pos += random->nextInt(MAX_Y - y1Pos);
	}
	int dy = y1Pos - boundingBox->y1;
	boundingBox->move(0, dy, 0);
	for (std::list<StructurePiece *>::iterator it = pieces.begin(); it != pieces.end(); it++)
	{
		(*it)->getBoundingBox()->move(0, dy, 0);
	}
}

void StructureStart::moveInsideHeights(Level *level, Random *random, int lowestAllowed, int highestAllowed)
{
	int heightSpan = highestAllowed - lowestAllowed + 1 - boundingBox->getYSpan();
	int y0Pos = 1;
	if (heightSpan > 1)
	{
		y0Pos = lowestAllowed + random->nextInt(heightSpan);
	}
	else
	{
		y0Pos = lowestAllowed;
	}
	int dy = y0Pos - boundingBox->y0;
	boundingBox->move(0, dy, 0);
	for (std::list<StructurePiece *>::iterator it = pieces.begin(); it != pieces.end(); it++)
	{
		(*it)->getBoundingBox()->move(0, dy, 0);
	}
}

bool StructureStart::isValid() { return true; }
