#include "StructurePiece.h"
#include "NetherBridgeRandom.h"
#include "../Level.h"
#include "../ChunkPos.h"
#include "../tile/Tile.h"
#include "../material/Material.h"
#include "../../../util/Random.h"
#include "../../Direction.h"

StructurePiece::StructurePiece(int genDepth)
{
	boundingBox = NULL;
	this->genDepth = genDepth;
	orientation = Direction::UNDEFINED;
}

StructurePiece::~StructurePiece()
{
	if (boundingBox != NULL) delete boundingBox;
}

void StructurePiece::addChildren(StructurePiece *startPiece, std::list<StructurePiece *> *pieces, Random *random)
{
}

BoundingBox *StructurePiece::getBoundingBox() { return boundingBox; }
int StructurePiece::getGenDepth() { return genDepth; }

bool StructurePiece::isInChunk(ChunkPos *pos)
{
	int cx = (pos->x << 4);
	int cz = (pos->z << 4);
	return boundingBox->intersects(cx, cz, cx + 15, cz + 15);
}

StructurePiece *StructurePiece::findCollisionPiece(std::list<StructurePiece *> *pieces, BoundingBox *box)
{
	for (std::list<StructurePiece *>::iterator it = pieces->begin(); it != pieces->end(); it++)
	{
		StructurePiece *piece = *it;
		if (piece->getBoundingBox() != NULL && piece->getBoundingBox()->intersects(box))
		{
			return piece;
		}
	}
	return NULL;
}

int StructurePiece::getWorldX(int x, int z)
{
	switch (orientation)
	{
	case Direction::NORTH:
	case Direction::SOUTH:
		return boundingBox->x0 + x;
	case Direction::WEST:
		return boundingBox->x1 - z;
	case Direction::EAST:
		return boundingBox->x0 + z;
	default:
		return x;
	}
}

int StructurePiece::getWorldY(int y)
{
	if (orientation == Direction::UNDEFINED) return y;
	return y + boundingBox->y0;
}

int StructurePiece::getWorldZ(int x, int z)
{
	switch (orientation)
	{
	case Direction::NORTH:
		return boundingBox->z1 - z;
	case Direction::SOUTH:
		return boundingBox->z0 + z;
	case Direction::WEST:
	case Direction::EAST:
		return boundingBox->z0 + x;
	default:
		return z;
	}
}

int StructurePiece::getOrientationData(int tile, int data)
{
	// Nether fortress only needs stair orientation remap (stairs_netherBricks).
	if (tile == Tile::stairs_netherBricks->id)
	{
		if (orientation == Direction::SOUTH)
		{
			if (data == 2) return 3;
			if (data == 3) return 2;
		}
		else if (orientation == Direction::WEST)
		{
			if (data == 0) return 2;
			if (data == 1) return 3;
			if (data == 2) return 0;
			if (data == 3) return 1;
		}
		else if (orientation == Direction::EAST)
		{
			if (data == 0) return 2;
			if (data == 1) return 3;
			if (data == 2) return 1;
			if (data == 3) return 0;
		}
	}
	return data;
}

void StructurePiece::placeBlock(Level *level, int block, int data, int x, int y, int z, BoundingBox *chunkBB)
{
	int worldX = getWorldX(x, z);
	int worldY = getWorldY(y);
	int worldZ = getWorldZ(x, z);

	if (!chunkBB->isInside(worldX, worldY, worldZ)) return;
	if (worldY == 0) return; // don't overwrite bedrock
	if (NetherBridgeRandomScope::active && level->getTileEntity(worldX,worldY,worldZ)) return;

	level->setTileAndDataNoUpdate(worldX, worldY, worldZ, block, data);
}

int StructurePiece::getBlock(Level *level, int x, int y, int z, BoundingBox *chunkBB)
{
	int worldX = getWorldX(x, z);
	int worldY = getWorldY(y);
	int worldZ = getWorldZ(x, z);

	if (!chunkBB->isInside(worldX, worldY, worldZ)) return 0;
	return level->getTile(worldX, worldY, worldZ);
}

void StructurePiece::generateAirBox(Level *level, BoundingBox *chunkBB, int x0, int y0, int z0, int x1, int y1, int z1)
{
	for (int y = y0; y <= y1; y++)
		for (int x = x0; x <= x1; x++)
			for (int z = z0; z <= z1; z++)
				placeBlock(level, 0, 0, x, y, z, chunkBB);
}

void StructurePiece::generateBox(Level *level, BoundingBox *chunkBB, int x0, int y0, int z0, int x1, int y1, int z1, int edgeTile, int fillTile, bool skipAir)
{
	for (int y = y0; y <= y1; y++)
	{
		for (int x = x0; x <= x1; x++)
		{
			for (int z = z0; z <= z1; z++)
			{
				if (skipAir && getBlock(level, x, y, z, chunkBB) == 0) continue;
				if (y == y0 || y == y1 || x == x0 || x == x1 || z == z0 || z == z1)
					placeBlock(level, edgeTile, 0, x, y, z, chunkBB);
				else
					placeBlock(level, fillTile, 0, x, y, z, chunkBB);
			}
		}
	}
}

void StructurePiece::generateBox(Level *level, BoundingBox *chunkBB, BoundingBox *boxBB, int edgeTile, int fillTile, bool skipAir)
{
	generateBox(level, chunkBB, boxBB->x0, boxBB->y0, boxBB->z0, boxBB->x1, boxBB->y1, boxBB->z1, edgeTile, fillTile, skipAir);
}

void StructurePiece::generateMaybeBox(Level *level, BoundingBox *chunkBB, Random *random, float probability, int x0, int y0, int z0, int x1, int y1, int z1, int edgeTile, int fillTile, bool skipAir)
{
	for (int y = y0; y <= y1; y++)
		for (int x = x0; x <= x1; x++)
			for (int z = z0; z <= z1; z++)
			{
				if (netherBridgeNextFloat(random) > probability) continue;
				if (skipAir && getBlock(level, x, y, z, chunkBB) == 0) continue;
				if (y == y0 || y == y1 || x == x0 || x == x1 || z == z0 || z == z1)
					placeBlock(level, edgeTile, 0, x, y, z, chunkBB);
				else
					placeBlock(level, fillTile, 0, x, y, z, chunkBB);
			}
}

void StructurePiece::maybeGenerateBlock(Level *level, BoundingBox *chunkBB, Random *random, float probability, int x, int y, int z, int tile, int data)
{
	if (netherBridgeNextFloat(random) < probability) placeBlock(level, tile, data, x, y, z, chunkBB);
}

void StructurePiece::generateUpperHalfSphere(Level *level, BoundingBox *chunkBB, int x0, int y0, int z0, int x1, int y1, int z1, int fillTile, bool skipAir)
{
	float diagX = (float)(x1 - x0 + 1);
	float diagY = (float)(y1 - y0 + 1);
	float diagZ = (float)(z1 - z0 + 1);
	float cx = x0 + diagX / 2;
	float cz = z0 + diagZ / 2;

	for (int y = y0; y <= y1; y++)
	{
		float ny = (float)(y - y0) / diagY;
		for (int x = x0; x <= x1; x++)
		{
			float nx = (float)(x - cx) / (diagX * 0.5f);
			for (int z = z0; z <= z1; z++)
			{
				float nz = (float)(z - cz) / (diagZ * 0.5f);
				if (skipAir && getBlock(level, x, y, z, chunkBB) == 0) continue;
				float dist = nx * nx + ny * ny + nz * nz;
				if (dist <= 1.05f) placeBlock(level, fillTile, 0, x, y, z, chunkBB);
			}
		}
	}
}

void StructurePiece::generateAirColumnUp(Level *level, int x, int startY, int z, BoundingBox *chunkBB)
{
	int worldX = getWorldX(x, z);
	int worldY = getWorldY(startY);
	int worldZ = getWorldZ(x, z);
	if (!chunkBB->isInside(worldX, worldY, worldZ)) return;
	while (!level->isEmptyTile(worldX, worldY, worldZ) && worldY < 127)
	{
		level->setTileAndDataNoUpdate(worldX, worldY, worldZ, 0, 0);
		worldY++;
	}
}

void StructurePiece::fillColumnDown(Level *level, int tile, int tileData, int x, int startY, int z, BoundingBox *chunkBB)
{
	int worldX = getWorldX(x, z);
	int worldY = getWorldY(startY);
	int worldZ = getWorldZ(x, z);
	if (!chunkBB->isInside(worldX, worldY, worldZ)) return;
	while ((level->isEmptyTile(worldX, worldY, worldZ) || level->getMaterial(worldX, worldY, worldZ)->isLiquid()) && worldY > 1)
	{
		level->setTileAndDataNoUpdate(worldX, worldY, worldZ, tile, tileData);
		worldY--;
	}
}
