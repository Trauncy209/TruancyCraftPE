#include "NetherBridgePieces.h"
#include "NetherBridgeRandom.h"
#include "NetherFiniteNativeWorld.h"
#include "../Level.h"
#include "../tile/Tile.h"
#include "../../../util/Random.h"
#include "../../Direction.h"
#include <cstddef>
#include <cstdlib>
#include "../tile/entity/MobSpawnerTileEntity.h"
#include "../tile/entity/ChestTileEntity.h"
#include "../../item/Item.h"
#include <stdint.h>

// ---- PieceWeight statics ----
NetherBridgePieces::PieceWeight *NetherBridgePieces::bridgePieceWeights[NetherBridgePieces::BRIDGE_PIECEWEIGHTS_COUNT] =
{
	new NetherBridgePieces::PieceWeight(NetherBridgePieces::EPieceClass_BridgeStraight, 30, 0, true),
	new NetherBridgePieces::PieceWeight(NetherBridgePieces::EPieceClass_BridgeCrossing, 10, 4),
	new NetherBridgePieces::PieceWeight(NetherBridgePieces::EPieceClass_MonsterThrone, 15, 2),
	new NetherBridgePieces::PieceWeight(NetherBridgePieces::EPieceClass_CastleEntrance, 15, 1),
	new NetherBridgePieces::PieceWeight(NetherBridgePieces::EPieceClass_RoomCrossing, 10, 4),
	new NetherBridgePieces::PieceWeight(NetherBridgePieces::EPieceClass_StairsRoom, 10, 3),
};

NetherBridgePieces::PieceWeight *NetherBridgePieces::castlePieceWeights[NetherBridgePieces::CASTLE_PIECEWEIGHTS_COUNT] =
{
	new NetherBridgePieces::PieceWeight(NetherBridgePieces::EPieceClass_CastleStalkRoom, 30, 2),
	new NetherBridgePieces::PieceWeight(NetherBridgePieces::EPieceClass_CastleSmallCorridorPiece, 25, 0, true),
	new NetherBridgePieces::PieceWeight(NetherBridgePieces::EPieceClass_CastleSmallCorridorCrossingPiece, 15, 5),
	new NetherBridgePieces::PieceWeight(NetherBridgePieces::EPieceClass_CastleSmallCorridorRightTurnPiece, 5, 10),
	new NetherBridgePieces::PieceWeight(NetherBridgePieces::EPieceClass_CastleSmallCorridorLeftTurnPiece, 5, 10),
	new NetherBridgePieces::PieceWeight(NetherBridgePieces::EPieceClass_CastleCorridorStairsPiece, 10, 3, true),
	new NetherBridgePieces::PieceWeight(NetherBridgePieces::EPieceClass_CastleCorridorTBalconyPiece, 7, 2),
};


NetherBridgePieces::NetherBridgePiece *NetherBridgePieces::findAndCreateBridgePieceFactory(PieceWeight *piece, std::list<StructurePiece *> *pieces, Random *random, int footX, int footY, int footZ, int direction, int depth)
{
	EPieceClass pc = piece->pieceClass;
	NetherBridgePiece *sp = NULL;
	if (pc == EPieceClass_BridgeStraight) sp = BridgeStraight::createPiece(pieces, random, footX, footY, footZ, direction, depth);
	else if (pc == EPieceClass_BridgeCrossing) sp = BridgeCrossing::createPiece(pieces, random, footX, footY, footZ, direction, depth);
	else if (pc == EPieceClass_RoomCrossing) sp = RoomCrossing::createPiece(pieces, random, footX, footY, footZ, direction, depth);
	else if (pc == EPieceClass_StairsRoom) sp = StairsRoom::createPiece(pieces, random, footX, footY, footZ, direction, depth);
	else if (pc == EPieceClass_MonsterThrone) sp = MonsterThrone::createPiece(pieces, random, footX, footY, footZ, direction, depth);
	else if (pc == EPieceClass_CastleEntrance) sp = CastleEntrance::createPiece(pieces, random, footX, footY, footZ, direction, depth);
	else if (pc == EPieceClass_CastleSmallCorridorPiece) sp = CastleSmallCorridorPiece::createPiece(pieces, random, footX, footY, footZ, direction, depth);
	else if (pc == EPieceClass_CastleSmallCorridorRightTurnPiece) sp = CastleSmallCorridorRightTurnPiece::createPiece(pieces, random, footX, footY, footZ, direction, depth);
	else if (pc == EPieceClass_CastleSmallCorridorLeftTurnPiece) sp = CastleSmallCorridorLeftTurnPiece::createPiece(pieces, random, footX, footY, footZ, direction, depth);
	else if (pc == EPieceClass_CastleCorridorStairsPiece) sp = CastleCorridorStairsPiece::createPiece(pieces, random, footX, footY, footZ, direction, depth);
	else if (pc == EPieceClass_CastleCorridorTBalconyPiece) sp = CastleCorridorTBalconyPiece::createPiece(pieces, random, footX, footY, footZ, direction, depth);
	else if (pc == EPieceClass_CastleSmallCorridorCrossingPiece) sp = CastleSmallCorridorCrossingPiece::createPiece(pieces, random, footX, footY, footZ, direction, depth);
	else if (pc == EPieceClass_CastleStalkRoom) sp = CastleStalkRoom::createPiece(pieces, random, footX, footY, footZ, direction, depth);
	return sp;
}

NetherBridgePieces::NetherBridgePiece::NetherBridgePiece(int genDepth) : StructurePiece(genDepth) {}

void NetherBridgePieces::NetherBridgePiece::placeBlock(Level* level,int block,int data,int x,int y,int z,BoundingBox* chunkBB) {
    int wx=getWorldX(x,z),wy=getWorldY(y),wz=getWorldZ(x,z);
    const bool unlimited=level->getLevelData()->getGeneratorVersion()==LGV_INFINITE;
    if(!chunkBB->isInside(wx,wy,wz) || wy<=0 || wy>=Level::DEPTH-1 ||
        (!unlimited && (wx<0 || wz<0 || wx>=LEVEL_WIDTH || wz>=LEVEL_DEPTH))) return;
    // Deferred population must preserve EVERY existing tile entity/inventory,
    // including newly supported brewing stands and ordinary furnaces.
    if(level->getTileEntity(wx,wy,wz)) return;
    level->setTileAndDataNoUpdate(wx,wy,wz,block,data);
}

void NetherBridgePieces::NetherBridgePiece::generateBox(Level* level,BoundingBox* clip,int x0,int y0,int z0,int x1,int y1,int z1,int edge,int fill,bool skipAir) {
    for(int y=y0;y<=y1;++y) for(int x=x0;x<=x1;++x) for(int z=z0;z<=z1;++z) {
        if(skipAir && getBlock(level,x,y,z,clip)==0) continue;
        bool boundary=y==y0 || y==y1 || x==x0 || x==x1 || z==z0 || z==z1;
        placeBlock(level,boundary?edge:fill,0,x,y,z,clip);
    }
}

int NetherBridgePieces::NetherBridgePiece::updatePieceWeight(std::list<PieceWeight *> *currentPieces)
{
    if(NetherBridgeRandomScope::active) {

	bool hasAnyPieces = false;
	int totalWeight = 0;
	for( auto it = currentPieces->begin(); it != currentPieces->end(); it++ )
	{
		PieceWeight *piece = *it;

		if (piece->maxPlaceCount > 0 && piece->placeCount < piece->maxPlaceCount)
		{
			hasAnyPieces = true;
		}
		totalWeight += piece->weight;
	}
	return (hasAnyPieces ? totalWeight : -1);

    }

	bool hasAny = false;
	int total = 0;
	for (std::list<PieceWeight *>::iterator it = currentPieces->begin(); it != currentPieces->end(); it++)
	{
		PieceWeight *p = *it;
		if (p->maxPlaceCount > 0 && p->placeCount < p->maxPlaceCount) hasAny = true;
		total += p->weight;
	}
	return hasAny ? total : -1;
}

NetherBridgePieces::NetherBridgePiece *NetherBridgePieces::NetherBridgePiece::generatePiece(StartPiece *startPiece, std::list<PieceWeight *> *currentPieces, std::list<StructurePiece *> *pieces, Random *random, int footX, int footY, int footZ, int direction, int depth)
{
    if(NetherBridgeRandomScope::active) {

	int totalWeight = updatePieceWeight(currentPieces);
	bool doStuff = totalWeight > 0 && depth <= MAX_DEPTH;

	int numAttempts = 0;
	while (numAttempts < 5 && doStuff)
	{
		numAttempts++;

		int weightSelection = netherBridgeNextInt(random,totalWeight);
		for( auto it = currentPieces->begin(); it != currentPieces->end(); it++ )
		{
			PieceWeight *piece = *it;
			weightSelection -= piece->weight;
			if (weightSelection < 0)
			{
				if (!piece->doPlace(depth) || (piece == startPiece->previousPiece && !piece->allowInRow))
				{
					break;
				}

				NetherBridgePiece *structurePiece = findAndCreateBridgePieceFactory(piece, pieces, random, footX, footY, footZ, direction, depth);
				if (structurePiece != NULL)
				{
					piece->placeCount++;
					startPiece->previousPiece = piece;

					if (!piece->isValid())
					{
						currentPieces->remove(piece);
					}
					return structurePiece;
				}
			}
		}
	}
	{
		return BridgeEndFiller::createPiece(pieces, random, footX, footY, footZ, direction, depth);
	}


    }

	int totalWeight = updatePieceWeight(currentPieces);
	bool doStuff = totalWeight > 0 && depth <= MAX_DEPTH;
	int numAttempts = 0;
	while (numAttempts < 5 && doStuff)
	{
		numAttempts++;
		int weightSelection = netherBridgeNextInt(random,totalWeight);
		for (std::list<PieceWeight *>::iterator it = currentPieces->begin(); it != currentPieces->end(); it++)
		{
			PieceWeight *p = *it;
			weightSelection -= p->weight;
			if (weightSelection < 0)
			{
				if (!p->doPlace(depth) || (p == startPiece->previousPiece && !p->allowInRow)) break;
				NetherBridgePiece *sp = findAndCreateBridgePieceFactory(p, pieces, random, footX, footY, footZ, direction, depth);
				if (sp != NULL)
				{
					p->placeCount++;
					startPiece->previousPiece = p;
					if (!p->isValid())
					{
						std::list<PieceWeight *>::iterator rm = currentPieces->begin();
						while (rm != currentPieces->end() && *rm != p) rm++;
						if (rm != currentPieces->end()) currentPieces->erase(rm);
					}
					return sp;
				}
			}
		}
	}
	return BridgeEndFiller::createPiece(pieces, random, footX, footY, footZ, direction, depth);
}

StructurePiece *NetherBridgePieces::NetherBridgePiece::generateAndAddPiece(StartPiece *startPiece, std::list<StructurePiece *> *pieces, Random *random, int footX, int footY, int footZ, int direction, int depth, bool isCastle)
{
    if(NetherBridgeRandomScope::active) {

	if (abs(footX - startPiece->getBoundingBox()->x0) > 7 * 16 || abs(footZ - startPiece->getBoundingBox()->z0) > 7 * 16)
	{
		return BridgeEndFiller::createPiece(pieces, random, footX, footY, footZ, direction, depth);
	}
	std::list<PieceWeight *> *availablePieces = &startPiece->availableBridgePieces;
	if (isCastle)
	{
		availablePieces = &startPiece->availableCastlePieces;
	}
	StructurePiece *newPiece = generatePiece(startPiece, availablePieces, pieces, random, footX, footY, footZ, direction, depth + 1);
	if (newPiece != NULL)
	{
		pieces->push_back(newPiece);
		startPiece->pendingChildren.push_back(newPiece);
	}
	return newPiece;

    }

	if (std::abs(footX - startPiece->getBoundingBox()->x0) > 7 * 16 || std::abs(footZ - startPiece->getBoundingBox()->z0) > 7 * 16)
	{
		return BridgeEndFiller::createPiece(pieces, random, footX, footY, footZ, direction, depth);
	}
	std::list<PieceWeight *> *availablePieces = &startPiece->availableBridgePieces;
	if (isCastle) availablePieces = &startPiece->availableCastlePieces;
	StructurePiece *newPiece = generatePiece(startPiece, availablePieces, pieces, random, footX, footY, footZ, direction, depth + 1);
	if (newPiece != NULL)
	{
		pieces->push_back(newPiece);
		startPiece->pendingChildren.push_back(newPiece);
	}
	return newPiece;
}

StructurePiece *NetherBridgePieces::NetherBridgePiece::generateChildForward(StartPiece *s, std::list<StructurePiece *> *pieces, Random *random, int xOff, int yOff, bool isCastle)
{
    if(NetherBridgeRandomScope::active) {

	switch (orientation)
	{
	case Direction::NORTH:
		return generateAndAddPiece(s, pieces, random, boundingBox->x0 + xOff, boundingBox->y0 + yOff, boundingBox->z0 - 1, orientation, getGenDepth(), isCastle);
	case Direction::SOUTH:
		return generateAndAddPiece(s, pieces, random, boundingBox->x0 + xOff, boundingBox->y0 + yOff, boundingBox->z1 + 1, orientation, getGenDepth(), isCastle);
	case Direction::WEST:
		return generateAndAddPiece(s, pieces, random, boundingBox->x0 - 1, boundingBox->y0 + yOff, boundingBox->z0 + xOff, orientation, getGenDepth(), isCastle);
	case Direction::EAST:
		return generateAndAddPiece(s, pieces, random, boundingBox->x1 + 1, boundingBox->y0 + yOff, boundingBox->z0 + xOff, orientation, getGenDepth(), isCastle);
	}
	return NULL;

    }

	switch (orientation)
	{
	case Direction::NORTH: return generateAndAddPiece(s, pieces, random, boundingBox->x0 + xOff, boundingBox->y0 + yOff, boundingBox->z0 - 1, orientation, getGenDepth(), isCastle);
	case Direction::SOUTH: return generateAndAddPiece(s, pieces, random, boundingBox->x0 + xOff, boundingBox->y0 + yOff, boundingBox->z1 + 1, orientation, getGenDepth(), isCastle);
	case Direction::WEST:  return generateAndAddPiece(s, pieces, random, boundingBox->x0 - 1, boundingBox->y0 + yOff, boundingBox->z0 + xOff, orientation, getGenDepth(), isCastle);
	case Direction::EAST:  return generateAndAddPiece(s, pieces, random, boundingBox->x1 + 1, boundingBox->y0 + yOff, boundingBox->z0 + xOff, orientation, getGenDepth(), isCastle);
	}
	return NULL;
}

StructurePiece *NetherBridgePieces::NetherBridgePiece::generateChildLeft(StartPiece *s, std::list<StructurePiece *> *pieces, Random *random, int yOff, int zOff, bool isCastle)
{
    if(NetherBridgeRandomScope::active) {

	switch (orientation)
	{
	case Direction::NORTH:
		return generateAndAddPiece(s, pieces, random, boundingBox->x0 - 1, boundingBox->y0 + yOff, boundingBox->z0 + zOff, Direction::WEST, getGenDepth(), isCastle);
	case Direction::SOUTH:
		return generateAndAddPiece(s, pieces, random, boundingBox->x0 - 1, boundingBox->y0 + yOff, boundingBox->z0 + zOff, Direction::WEST, getGenDepth(), isCastle);
	case Direction::WEST:
		return generateAndAddPiece(s, pieces, random, boundingBox->x0 + zOff, boundingBox->y0 + yOff, boundingBox->z0 - 1, Direction::NORTH, getGenDepth(), isCastle);
	case Direction::EAST:
		return generateAndAddPiece(s, pieces, random, boundingBox->x0 + zOff, boundingBox->y0 + yOff, boundingBox->z0 - 1, Direction::NORTH, getGenDepth(), isCastle);
	}
	return NULL;

    }

	switch (orientation)
	{
	case Direction::NORTH: return generateAndAddPiece(s, pieces, random, boundingBox->x0 - 1, boundingBox->y0 + yOff, boundingBox->z0 + zOff, Direction::WEST, getGenDepth(), isCastle);
	case Direction::SOUTH: return generateAndAddPiece(s, pieces, random, boundingBox->x0 - 1, boundingBox->y0 + yOff, boundingBox->z0 + zOff, Direction::WEST, getGenDepth(), isCastle);
	case Direction::WEST:  return generateAndAddPiece(s, pieces, random, boundingBox->x0 + zOff, boundingBox->y0 + yOff, boundingBox->z0 - 1, Direction::NORTH, getGenDepth(), isCastle);
	case Direction::EAST:  return generateAndAddPiece(s, pieces, random, boundingBox->x0 + zOff, boundingBox->y0 + yOff, boundingBox->z0 - 1, Direction::NORTH, getGenDepth(), isCastle);
	}
	return NULL;
}

StructurePiece *NetherBridgePieces::NetherBridgePiece::generateChildRight(StartPiece *s, std::list<StructurePiece *> *pieces, Random *random, int yOff, int zOff, bool isCastle)
{
    if(NetherBridgeRandomScope::active) {

	switch (orientation)
	{
	case Direction::NORTH:
		return generateAndAddPiece(s, pieces, random, boundingBox->x1 + 1, boundingBox->y0 + yOff, boundingBox->z0 + zOff, Direction::EAST, getGenDepth(), isCastle);
	case Direction::SOUTH:
		return generateAndAddPiece(s, pieces, random, boundingBox->x1 + 1, boundingBox->y0 + yOff, boundingBox->z0 + zOff, Direction::EAST, getGenDepth(), isCastle);
	case Direction::WEST:
		return generateAndAddPiece(s, pieces, random, boundingBox->x0 + zOff, boundingBox->y0 + yOff, boundingBox->z1 + 1, Direction::SOUTH, getGenDepth(), isCastle);
	case Direction::EAST:
		return generateAndAddPiece(s, pieces, random, boundingBox->x0 + zOff, boundingBox->y0 + yOff, boundingBox->z1 + 1, Direction::SOUTH, getGenDepth(), isCastle);
	}
	return NULL;

    }

	switch (orientation)
	{
	case Direction::NORTH: return generateAndAddPiece(s, pieces, random, boundingBox->x1 + 1, boundingBox->y0 + yOff, boundingBox->z0 + zOff, Direction::EAST, getGenDepth(), isCastle);
	case Direction::SOUTH: return generateAndAddPiece(s, pieces, random, boundingBox->x1 + 1, boundingBox->y0 + yOff, boundingBox->z0 + zOff, Direction::EAST, getGenDepth(), isCastle);
	case Direction::WEST:  return generateAndAddPiece(s, pieces, random, boundingBox->x0 + zOff, boundingBox->y0 + yOff, boundingBox->z1 + 1, Direction::SOUTH, getGenDepth(), isCastle);
	case Direction::EAST:  return generateAndAddPiece(s, pieces, random, boundingBox->x0 + zOff, boundingBox->y0 + yOff, boundingBox->z1 + 1, Direction::SOUTH, getGenDepth(), isCastle);
	}
	return NULL;
}

bool NetherBridgePieces::NetherBridgePiece::isOkBox(BoundingBox *box, StartPiece *startPiece)
{
	if (box == NULL) return false;
	if(startPiece && startPiece->m_level && startPiece->m_level->getLevelData()->getGeneratorVersion()==LGV_INFINITE)
		return box->y0>LOWEST_Y_POSITION && box->x0>-Level::MAX_LEVEL_SIZE+1 && box->z0>-Level::MAX_LEVEL_SIZE+1 &&
			box->x1<Level::MAX_LEVEL_SIZE-1 && box->z1<Level::MAX_LEVEL_SIZE-1;
	if(NetherBridgeRandomScope::active) return box->y0 > LOWEST_Y_POSITION &&
		box->x0 > 1 && box->z0 > 1 && box->x1 < LEVEL_WIDTH-1 && box->z1 < LEVEL_DEPTH-1;
	return box->y0 > LOWEST_Y_POSITION && box->y1 < Level::DEPTH-5 &&
		box->x0 >= 1 && box->z0 >= 1 && box->x1 < LEVEL_WIDTH-1 && box->z1 < LEVEL_DEPTH-1;
}

void NetherBridgePieces::NetherBridgePiece::generateLightPost(Level *level, Random *random, BoundingBox *chunkBB, int x, int y, int z, int xOff, int zOff)
{
    if(NetherBridgeRandomScope::active) {

	int worldX = getWorldX(x, z);
	int worldY = getWorldY(y);
	int worldZ = getWorldZ(x, z);

	if (!chunkBB->isInside(worldX, worldY, worldZ))
	{
		return;
	}

	if (level->isEmptyTile(worldX, worldY, worldZ) && level->isEmptyTile(worldX, worldY + 1, worldZ) && level->isEmptyTile(worldX, worldY + 2, worldZ)
		&& level->isEmptyTile(worldX, worldY + 3, worldZ))
	{
		level->setTileAndDataNoUpdate(worldX, worldY, worldZ, 113, 0);
		level->setTileAndDataNoUpdate(worldX, worldY + 1, worldZ, 113, 0);
		level->setTileAndDataNoUpdate(worldX, worldY + 2, worldZ, 113, 0);
		level->setTileAndDataNoUpdate(worldX, worldY + 3, worldZ, 113, 0);
		placeBlock(level, 113, 0, x + xOff, y + 3, z + zOff, chunkBB);
		placeBlock(level, 89, 0, x + xOff, y + 2, z + zOff, chunkBB);
	}

return;
    }

	int worldX = getWorldX(x, z);
	int worldY = getWorldY(y);
	int worldZ = getWorldZ(x, z);
	if (!chunkBB->isInside(worldX, worldY, worldZ)) return;
	if (level->isEmptyTile(worldX, worldY, worldZ) && level->isEmptyTile(worldX, worldY + 1, worldZ) && level->isEmptyTile(worldX, worldY + 2, worldZ) && level->isEmptyTile(worldX, worldY + 3, worldZ))
	{
		level->setTileAndDataNoUpdate(worldX, worldY, worldZ, Tile::netherFence->id, 0);
		level->setTileAndDataNoUpdate(worldX, worldY + 1, worldZ, Tile::netherFence->id, 0);
		level->setTileAndDataNoUpdate(worldX, worldY + 2, worldZ, Tile::netherFence->id, 0);
		level->setTileAndDataNoUpdate(worldX, worldY + 3, worldZ, Tile::netherFence->id, 0);
		placeBlock(level, Tile::netherFence->id, 0, x + xOff, y + 3, z + zOff, chunkBB);
		placeBlock(level, Tile::lightGem->id, 0, x + xOff, y + 2, z + zOff, chunkBB);
	}
}
void NetherBridgePieces::NetherBridgePiece::generateLightPostFacingRight(Level *l, Random *r, BoundingBox *b, int x, int y, int z) {
    if(NetherBridgeRandomScope::active) {

	generateLightPost(l, r, b, x, y, z, 1, 0);

return;
    }
 generateLightPost(l, r, b, x, y, z, 1, 0); }
void NetherBridgePieces::NetherBridgePiece::generateLightPostFacingLeft(Level *l, Random *r, BoundingBox *b, int x, int y, int z) {
    if(NetherBridgeRandomScope::active) {

	generateLightPost(l, r, b, x, y, z, -1, 0);

return;
    }
 generateLightPost(l, r, b, x, y, z, -1, 0); }
void NetherBridgePieces::NetherBridgePiece::generateLightPostFacingUp(Level *l, Random *r, BoundingBox *b, int x, int y, int z) {
    if(NetherBridgeRandomScope::active) {

	generateLightPost(l, r, b, x, y, z, 0, 1);

return;
    }
 generateLightPost(l, r, b, x, y, z, 0, 1); }
void NetherBridgePieces::NetherBridgePiece::generateLightPostFacingDown(Level *l, Random *r, BoundingBox *b, int x, int y, int z) {
    if(NetherBridgeRandomScope::active) {

	generateLightPost(l, r, b, x, y, z, 0, -1);

return;
    }
 generateLightPost(l, r, b, x, y, z, 0, -1); }

// ===================== BridgeStraight =====================
NetherBridgePieces::BridgeStraight::BridgeStraight(int genDepth, Random *random, BoundingBox *box, int direction) : NetherBridgePiece(genDepth)
{
    if(NetherBridgeRandomScope::active) {

	orientation = direction;
	boundingBox = box;

return;
    }

	orientation = direction;
	boundingBox = box;
}
void NetherBridgePieces::BridgeStraight::addChildren(StructurePiece *startPiece, std::list<StructurePiece *> *pieces, Random *random)
{
    if(NetherBridgeRandomScope::active) {

	generateChildForward((StartPiece *) startPiece, pieces, random, 1, 3, false);

return;
    }

	generateChildForward((StartPiece *)startPiece, pieces, random, 1, 3, false);
}
NetherBridgePieces::BridgeStraight *NetherBridgePieces::BridgeStraight::createPiece(std::list<StructurePiece *> *pieces, Random *random, int footX, int footY, int footZ, int direction, int genDepth)
{
    if(NetherBridgeRandomScope::active) {

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -1, -3, 0, 5, 10, 19, direction);

	StartPiece *startPiece = NULL;	
	if(pieces != NULL) startPiece = ((NetherBridgePieces::StartPiece *) pieces->front());

    if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL)
	{
		delete box;
		return NULL;
	}

	return new BridgeStraight(genDepth, random, box, direction);

    }

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -1, -3, 0, width, height, depth, direction);
	StartPiece *startPiece = NULL;
	if (pieces != NULL && !pieces->empty()) startPiece = ((NetherBridgePieces::StartPiece *)pieces->front());
	if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL) { delete box; return NULL; }
	return new BridgeStraight(genDepth, random, box, direction);
}
bool NetherBridgePieces::BridgeStraight::postProcess(Level *level, Random *random, BoundingBox *chunkBB)
{
    if(NetherBridgeRandomScope::active) {

	// floor
	generateBox(level, chunkBB, 0, 3, 0, 5 - 1, 4, 19 - 1, 112, 112, false);
	// room air
	generateBox(level, chunkBB, 1, 5, 0, 3, 7, 19 - 1, 0, 0, false);

	// hand rails
	generateBox(level, chunkBB, 0, 5, 0, 0, 5, 19 - 1, 112, 112, false);
	generateBox(level, chunkBB, 4, 5, 0, 4, 5, 19 - 1, 112, 112, false);

	// supports
	generateBox(level, chunkBB, 0, 2, 0, 4, 2, 5, 112, 112, false);
	generateBox(level, chunkBB, 0, 2, 13, 4, 2, 18, 112, 112, false);
	generateBox(level, chunkBB, 0, 0, 0, 4, 1, 3, 112, 112, false);
	generateBox(level, chunkBB, 0, 0, 15, 4, 1, 18, 112, 112, false);

	for (int x = 0; x <= 4; x++)
	{
		for (int z = 0; z <= 2; z++)
		{
			fillColumnDown(level, 112, 0, x, -1, z, chunkBB);
			fillColumnDown(level, 112, 0, x, -1, 18 - z, chunkBB);
		}
	}

	generateBox(level, chunkBB, 0, 1, 1, 0, 4, 1, 113, 113, false);
	generateBox(level, chunkBB, 0, 3, 4, 0, 4, 4, 113, 113, false);
	generateBox(level, chunkBB, 0, 3, 14, 0, 4, 14, 113, 113, false);
	generateBox(level, chunkBB, 0, 1, 17, 0, 4, 17, 113, 113, false);
	generateBox(level, chunkBB, 4, 1, 1, 4, 4, 1, 113, 113, false);
	generateBox(level, chunkBB, 4, 3, 4, 4, 4, 4, 113, 113, false);
	generateBox(level, chunkBB, 4, 3, 14, 4, 4, 14, 113, 113, false);
	generateBox(level, chunkBB, 4, 1, 17, 4, 4, 17, 113, 113, false);

	return true;

    }

	generateBox(level, chunkBB, 0, 3, 0, width - 1, 4, depth - 1, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 1, 5, 0, 3, 7, depth - 1, 0, 0, false);
	generateBox(level, chunkBB, 0, 5, 0, 0, 5, depth - 1, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 4, 5, 0, 4, 5, depth - 1, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 2, 0, 4, 2, 5, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 2, 13, 4, 2, 18, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 0, 0, 4, 1, 3, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 0, 15, 4, 1, 18, Tile::netherBrick->id, Tile::netherBrick->id, false);
	for (int x = 0; x <= 4; x++)
		for (int z = 0; z <= 2; z++)
		{
			fillColumnDown(level, Tile::netherBrick->id, 0, x, -1, z, chunkBB);
			fillColumnDown(level, Tile::netherBrick->id, 0, x, -1, 18 - z, chunkBB);
		}
	generateBox(level, chunkBB, 0, 1, 1, 0, 4, 1, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 0, 3, 4, 0, 4, 4, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 0, 3, 14, 0, 4, 14, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 0, 1, 17, 0, 4, 17, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 4, 1, 1, 4, 4, 1, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 4, 3, 4, 4, 4, 4, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 4, 3, 14, 4, 4, 14, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 4, 1, 17, 4, 4, 17, Tile::netherFence->id, Tile::netherFence->id, false);
	return true;
}

// ===================== BridgeEndFiller =====================
NetherBridgePieces::BridgeEndFiller::BridgeEndFiller(int genDepth, Random *random, BoundingBox *box, int direction) : NetherBridgePiece(genDepth)
{
    if(NetherBridgeRandomScope::active) {

	orientation = direction;
	boundingBox = box;
	selfSeed = netherBridgeNextInt(random);

return;
    }

	orientation = direction;
	boundingBox = box;
	selfSeed = netherBridgeNextInt(random);
}
NetherBridgePieces::BridgeEndFiller *NetherBridgePieces::BridgeEndFiller::createPiece(std::list<StructurePiece *> *pieces, Random *random, int footX, int footY, int footZ, int direction, int genDepth)
{
    if(NetherBridgeRandomScope::active) {

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -1, -3, 0, 5, 10, 8, direction);

	StartPiece *startPiece = NULL;	
	if(pieces != NULL) startPiece = ((NetherBridgePieces::StartPiece *) pieces->front());

    if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL)
	{
		delete box;
		return NULL;
	}

	return new BridgeEndFiller(genDepth, random, box, direction);

    }

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -1, -3, 0, width, height, depth, direction);
	StartPiece *startPiece = NULL;
	if (pieces != NULL && !pieces->empty()) startPiece = ((NetherBridgePieces::StartPiece *)pieces->front());
	if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL) { delete box; return NULL; }
	return new BridgeEndFiller(genDepth, random, box, direction);
}
bool NetherBridgePieces::BridgeEndFiller::postProcess(Level *level, Random *random, BoundingBox *chunkBB)
{
    if(NetherBridgeRandomScope::active) {

	ReferenceNether::Random *selfRandom = new ReferenceNether::Random(selfSeed);

	// floor
	for (int x = 0; x <= 4; x++)
	{
		for (int y = 3; y <= 4; y++)
		{
			int z = selfRandom->nextInt(8);
			generateBox(level, chunkBB, x, y, 0, x, y, z, 112, 112, false);
		}
	}

	// hand rails
	{
		int z = selfRandom->nextInt(8);
		generateBox(level, chunkBB, 0, 5, 0, 0, 5, z, 112, 112, false);
	}
	{
		int z = selfRandom->nextInt(8);
		generateBox(level, chunkBB, 4, 5, 0, 4, 5, z, 112, 112, false);
	}

	// supports
	for (int x = 0; x <= 4; x++)
	{
		int z = selfRandom->nextInt(5);
		generateBox(level, chunkBB, x, 2, 0, x, 2, z, 112, 112, false);
	}
	for (int x = 0; x <= 4; x++)
	{
		for (int y = 0; y <= 1; y++)
		{
			int z = selfRandom->nextInt(3);
			generateBox(level, chunkBB, x, y, 0, x, y, z, 112, 112, false);
		}
	}

	delete selfRandom;

	return true;

    }

	Random selfRandom(selfSeed);
	ReferenceNether::Random referenceSelf(selfSeed);
	auto nextSelf=[&](int bound) { return NetherBridgeRandomScope::active ? referenceSelf.nextInt(bound) : selfRandom.nextInt(bound); };
	for (int x = 0; x <= 4; x++)
		for (int y = 3; y <= 4; y++)
		{
			int z = nextSelf(8);
			generateBox(level, chunkBB, x, y, 0, x, y, z, Tile::netherBrick->id, Tile::netherBrick->id, false);
		}
	{
		int z = nextSelf(8);
		generateBox(level, chunkBB, 0, 5, 0, 0, 5, z, Tile::netherBrick->id, Tile::netherBrick->id, false);
	}
	{
		int z = nextSelf(8);
		generateBox(level, chunkBB, 4, 5, 0, 4, 5, z, Tile::netherBrick->id, Tile::netherBrick->id, false);
	}
	for (int x = 0; x <= 4; x++)
	{
		int z = nextSelf(5);
		generateBox(level, chunkBB, x, 2, 0, x, 2, z, Tile::netherBrick->id, Tile::netherBrick->id, false);
	}
	for (int x = 0; x <= 4; x++)
		for (int y = 0; y <= 1; y++)
		{
			int z = nextSelf(3);
			generateBox(level, chunkBB, x, y, 0, x, y, z, Tile::netherBrick->id, Tile::netherBrick->id, false);
		}
	return true;
}

// ===================== BridgeCrossing =====================
NetherBridgePieces::BridgeCrossing::BridgeCrossing(int genDepth, Random *random, BoundingBox *box, int direction) : NetherBridgePiece(genDepth)
{
    if(NetherBridgeRandomScope::active) {

	orientation = direction;
	boundingBox = box;

return;
    }

	orientation = direction;
	boundingBox = box;
}
NetherBridgePieces::BridgeCrossing::BridgeCrossing(Random *random, int west, int north) : NetherBridgePiece(0)
{
    if(NetherBridgeRandomScope::active) {

	orientation = netherBridgeNextInt(random,4);

	switch (orientation)
	{
	case Direction::NORTH:
	case Direction::SOUTH:
		boundingBox = new BoundingBox(west, 64, north, west + 19 - 1, 64 + 10 - 1, north + 19 - 1);
		break;
	default:
		boundingBox = new BoundingBox(west, 64, north, west + 19 - 1, 64 + 10 - 1, north + 19 - 1);
		break;
	}

return;
    }

	orientation = netherBridgeNextInt(random,4);
	switch (orientation)
	{
	case Direction::NORTH:
	case Direction::SOUTH:
		boundingBox = new BoundingBox(west, 64, north, west + width - 1, 64 + height - 1, north + depth - 1);
		break;
	default:
		boundingBox = new BoundingBox(west, 64, north, west + depth - 1, 64 + height - 1, north + width - 1);
		break;
	}
}
void NetherBridgePieces::BridgeCrossing::addChildren(StructurePiece *startPiece, std::list<StructurePiece *> *pieces, Random *random)
{
    if(NetherBridgeRandomScope::active) {

	generateChildForward((StartPiece *) startPiece, pieces, random, 8, 3, false);
	generateChildLeft((StartPiece *) startPiece, pieces, random, 3, 8, false);
	generateChildRight((StartPiece *) startPiece, pieces, random, 3, 8, false);

return;
    }

	generateChildForward((StartPiece *)startPiece, pieces, random, 8, 3, false);
	generateChildLeft((StartPiece *)startPiece, pieces, random, 3, 8, false);
	generateChildRight((StartPiece *)startPiece, pieces, random, 3, 8, false);
}
NetherBridgePieces::BridgeCrossing *NetherBridgePieces::BridgeCrossing::createPiece(std::list<StructurePiece *> *pieces, Random *random, int footX, int footY, int footZ, int direction, int genDepth)
{
    if(NetherBridgeRandomScope::active) {

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -8, -3, 0, 19, 10, 19, direction);

	StartPiece *startPiece = NULL;	
	if(pieces != NULL) startPiece = ((NetherBridgePieces::StartPiece *) pieces->front());

    if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL)
	{
		delete box;
		return NULL;
	}

	return new BridgeCrossing(genDepth, random, box, direction);

    }

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -8, -3, 0, width, height, depth, direction);
	StartPiece *startPiece = NULL;
	if (pieces != NULL && !pieces->empty()) startPiece = ((NetherBridgePieces::StartPiece *)pieces->front());
	if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL) { delete box; return NULL; }
	return new BridgeCrossing(genDepth, random, box, direction);
}
bool NetherBridgePieces::BridgeCrossing::postProcess(Level *level, Random *random, BoundingBox *chunkBB)
{
    if(NetherBridgeRandomScope::active) {

	// floor
	generateBox(level, chunkBB, 7, 3, 0, 11, 4, 18, 112, 112, false);
	generateBox(level, chunkBB, 0, 3, 7, 18, 4, 11, 112, 112, false);
	// room air
	generateBox(level, chunkBB, 8, 5, 0, 10, 7, 18, 0, 0, false);
	generateBox(level, chunkBB, 0, 5, 8, 18, 7, 10, 0, 0, false);
	// hand rails
	generateBox(level, chunkBB, 7, 5, 0, 7, 5, 7, 112, 112, false);
	generateBox(level, chunkBB, 7, 5, 11, 7, 5, 18, 112, 112, false);
	generateBox(level, chunkBB, 11, 5, 0, 11, 5, 7, 112, 112, false);
	generateBox(level, chunkBB, 11, 5, 11, 11, 5, 18, 112, 112, false);
	generateBox(level, chunkBB, 0, 5, 7, 7, 5, 7, 112, 112, false);
	generateBox(level, chunkBB, 11, 5, 7, 18, 5, 7, 112, 112, false);
	generateBox(level, chunkBB, 0, 5, 11, 7, 5, 11, 112, 112, false);
	generateBox(level, chunkBB, 11, 5, 11, 18, 5, 11, 112, 112, false);

	// supports
	generateBox(level, chunkBB, 7, 2, 0, 11, 2, 5, 112, 112, false);
	generateBox(level, chunkBB, 7, 2, 13, 11, 2, 18, 112, 112, false);
	generateBox(level, chunkBB, 7, 0, 0, 11, 1, 3, 112, 112, false);
	generateBox(level, chunkBB, 7, 0, 15, 11, 1, 18, 112, 112, false);
	for (int x = 7; x <= 11; x++)
	{
		for (int z = 0; z <= 2; z++)
		{
			fillColumnDown(level, 112, 0, x, -1, z, chunkBB);
			fillColumnDown(level, 112, 0, x, -1, 18 - z, chunkBB);
		}
	}

	generateBox(level, chunkBB, 0, 2, 7, 5, 2, 11, 112, 112, false);
	generateBox(level, chunkBB, 13, 2, 7, 18, 2, 11, 112, 112, false);
	generateBox(level, chunkBB, 0, 0, 7, 3, 1, 11, 112, 112, false);
	generateBox(level, chunkBB, 15, 0, 7, 18, 1, 11, 112, 112, false);
	for (int x = 0; x <= 2; x++)
	{
		for (int z = 7; z <= 11; z++)
		{
			fillColumnDown(level, 112, 0, x, -1, z, chunkBB);
			fillColumnDown(level, 112, 0, 18 - x, -1, z, chunkBB);
		}
	}

	return true;

    }

	generateBox(level, chunkBB, 7, 3, 0, 11, 4, 18, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 3, 7, 18, 4, 11, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 8, 5, 0, 10, 7, 18, 0, 0, false);
	generateBox(level, chunkBB, 0, 5, 8, 18, 7, 10, 0, 0, false);
	generateBox(level, chunkBB, 7, 5, 0, 7, 5, 7, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 7, 5, 11, 7, 5, 18, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 11, 5, 0, 11, 5, 7, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 11, 5, 11, 11, 5, 18, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 5, 7, 7, 5, 7, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 11, 5, 7, 18, 5, 7, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 5, 11, 7, 5, 11, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 11, 5, 11, 18, 5, 11, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 7, 2, 0, 11, 2, 5, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 7, 2, 13, 11, 2, 18, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 7, 0, 0, 11, 1, 3, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 7, 0, 15, 11, 1, 18, Tile::netherBrick->id, Tile::netherBrick->id, false);
	for (int x = 7; x <= 11; x++)
		for (int z = 0; z <= 2; z++)
		{
			fillColumnDown(level, Tile::netherBrick->id, 0, x, -1, z, chunkBB);
			fillColumnDown(level, Tile::netherBrick->id, 0, x, -1, 18 - z, chunkBB);
		}
	generateBox(level, chunkBB, 0, 2, 7, 5, 2, 11, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 13, 2, 7, 18, 2, 11, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 0, 7, 3, 1, 11, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 15, 0, 7, 18, 1, 11, Tile::netherBrick->id, Tile::netherBrick->id, false);
	for (int x = 0; x <= 2; x++)
		for (int z = 7; z <= 11; z++)
		{
			fillColumnDown(level, Tile::netherBrick->id, 0, x, -1, z, chunkBB);
			fillColumnDown(level, Tile::netherBrick->id, 0, 18 - x, -1, z, chunkBB);
		}
	return true;
}

// ===================== StartPiece =====================
NetherBridgePieces::StartPiece::StartPiece(Random *random, int west, int north, Level *level) : BridgeCrossing(random, west, north)
{
	isLibraryAdded = false;
	previousPiece = NULL;
	m_level = level;
	ownedBridgeWeights.reserve(BRIDGE_PIECEWEIGHTS_COUNT);
	ownedCastleWeights.reserve(CASTLE_PIECEWEIGHTS_COUNT);
	for (int i = 0; i < BRIDGE_PIECEWEIGHTS_COUNT; i++)
	{
		ownedBridgeWeights.push_back(*bridgePieceWeights[i]);
		PieceWeight *p = &ownedBridgeWeights.back();
		p->placeCount = 0;
		availableBridgePieces.push_back(p);
	}
	for (int i = 0; i < CASTLE_PIECEWEIGHTS_COUNT; i++)
	{
		ownedCastleWeights.push_back(*castlePieceWeights[i]);
		PieceWeight *p = &ownedCastleWeights.back();
		p->placeCount = 0;
		availableCastlePieces.push_back(p);
	}
}

void NetherBridgePieces::StartPiece::addChildren(StructurePiece*,std::list<StructurePiece*>* pieces,Random* random) {
	if(NetherBridgeRandomScope::active) {
		BridgeCrossing::addChildren(this,pieces,random);
		return;
	}
	// A bounded mobile world must always contain its blaze encounter. Reserve
	// the forward branch before random expansion can consume or obstruct it.
	int x=boundingBox->x0+8,z=boundingBox->z0-1;
	if(orientation==Direction::SOUTH) z=boundingBox->z1+1;
	if(orientation==Direction::WEST) { x=boundingBox->x0-1; z=boundingBox->z0+8; }
	if(orientation==Direction::EAST) { x=boundingBox->x1+1; z=boundingBox->z0+8; }
	MonsterThrone* throne=MonsterThrone::createPiece(pieces,random,x,boundingBox->y0+3,z,orientation,1);
	if(throne) pieces->push_back(throne);
	generateChildLeft(this,pieces,random,3,8,false);
	generateChildRight(this,pieces,random,3,8,false);
}

bool NetherBridgePieces::StartPiece::postProcess(Level* level,Random* random,BoundingBox* chunkBB) {
	BridgeCrossing::postProcess(level,random,chunkBB);
	// Reference has no central loot chest. This gate never removes a tile:
	// saved legacy worlds continue through their historical policy unchanged.
	if(NetherBridgeRandomScope::active) return true;
	int x=getWorldX(8,8),y=getWorldY(5),z=getWorldZ(8,8);
	if(chunkBB->isInside(x,y,z) && !level->getTileEntity(x,y,z)) {
		level->setTile(x,y,z,Tile::chest->id);
		ChestTileEntity* chest=dynamic_cast<ChestTileEntity*>(level->getTileEntity(x,y,z));
		if(chest) {
			// Native subset of reference fortress loot: no unsupported horse armor,
			// saddle or enchantment IDs. Coordinate seed is independent of stamping order.
			Random loot((long)(uint64_t(level->getSeed()) ^ uint64_t(x)*341873128712ULL ^ uint64_t(z)*132897987541ULL));
			Item* items[]={Item::emerald,Item::ironIngot,Item::goldIngot,Item::sword_gold,Item::chestplate_gold,Item::flintAndSteel};
			const int weights[]={5,5,15,5,5,5};
			int count=2+loot.nextInt(3);
			for(int i=0;i<count;++i) {
				int w=loot.nextInt(40),which=0;
				while(which<5 && (w-=weights[which])>=0) ++which;
				int amount=which<3?1+loot.nextInt(which==1?5:3):1;
				int slot=loot.nextInt(27);
				while(chest->getItem(slot) && chest->getItem(slot)->count>0) slot=(slot+1)%27;
				chest->setItem(slot,new ItemInstance(items[which],amount,0));
			}
			chest->setChanged();
		}
	}
	return true;
}

// ===================== RoomCrossing =====================
NetherBridgePieces::RoomCrossing::RoomCrossing(int genDepth, Random *random, BoundingBox *box, int direction) : NetherBridgePiece(genDepth)
{
    if(NetherBridgeRandomScope::active) {

	orientation = direction;
	boundingBox = box;

return;
    }

	orientation = direction;
	boundingBox = box;
}
void NetherBridgePieces::RoomCrossing::addChildren(StructurePiece *startPiece, std::list<StructurePiece *> *pieces, Random *random)
{
    if(NetherBridgeRandomScope::active) {

	generateChildForward((StartPiece *) startPiece, pieces, random, 2, 0, false);
	generateChildLeft((StartPiece *) startPiece, pieces, random, 0, 2, false);
	generateChildRight((StartPiece *) startPiece, pieces, random, 0, 2, false);

return;
    }

	generateChildForward((StartPiece *)startPiece, pieces, random, 2, 0, false);
	generateChildLeft((StartPiece *)startPiece, pieces, random, 0, 2, false);
	generateChildRight((StartPiece *)startPiece, pieces, random, 0, 2, false);
}
NetherBridgePieces::RoomCrossing *NetherBridgePieces::RoomCrossing::createPiece(std::list<StructurePiece *> *pieces, Random *random, int footX, int footY, int footZ, int direction, int genDepth)
{
    if(NetherBridgeRandomScope::active) {

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -2, 0, 0, 7, 9, 7, direction);

	StartPiece *startPiece = NULL;	
	if(pieces != NULL) startPiece = ((NetherBridgePieces::StartPiece *) pieces->front());

    if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL)
	{
		delete box;
		return NULL;
	}

	return new RoomCrossing(genDepth, random, box, direction);

    }

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -2, 0, 0, width, height, depth, direction);
	StartPiece *startPiece = NULL;
	if (pieces != NULL && !pieces->empty()) startPiece = ((NetherBridgePieces::StartPiece *)pieces->front());
	if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL) { delete box; return NULL; }
	return new RoomCrossing(genDepth, random, box, direction);
}
bool NetherBridgePieces::RoomCrossing::postProcess(Level *level, Random *random, BoundingBox *chunkBB)
{
    if(NetherBridgeRandomScope::active) {

	// floor
	generateBox(level, chunkBB, 0, 0, 0, 7 - 1, 1, 7 - 1, 112, 112, false);
	// room air
	generateBox(level, chunkBB, 0, 2, 0, 6, 7, 6, 0, 0, false);

	// walls
	generateBox(level, chunkBB, 0, 2, 0, 1, 6, 0, 112, 112, false);
	generateBox(level, chunkBB, 0, 2, 6, 1, 6, 6, 112, 112, false);
	generateBox(level, chunkBB, 5, 2, 0, 6, 6, 0, 112, 112, false);
	generateBox(level, chunkBB, 5, 2, 6, 6, 6, 6, 112, 112, false);
	generateBox(level, chunkBB, 0, 2, 0, 0, 6, 1, 112, 112, false);
	generateBox(level, chunkBB, 0, 2, 5, 0, 6, 6, 112, 112, false);
	generateBox(level, chunkBB, 6, 2, 0, 6, 6, 1, 112, 112, false);
	generateBox(level, chunkBB, 6, 2, 5, 6, 6, 6, 112, 112, false);

	// entries
	generateBox(level, chunkBB, 2, 6, 0, 4, 6, 0, 112, 112, false);
	generateBox(level, chunkBB, 2, 5, 0, 4, 5, 0, 113, 113, false);
	generateBox(level, chunkBB, 2, 6, 6, 4, 6, 6, 112, 112, false);
	generateBox(level, chunkBB, 2, 5, 6, 4, 5, 6, 113, 113, false);
	generateBox(level, chunkBB, 0, 6, 2, 0, 6, 4, 112, 112, false);
	generateBox(level, chunkBB, 0, 5, 2, 0, 5, 4, 113, 113, false);
	generateBox(level, chunkBB, 6, 6, 2, 6, 6, 4, 112, 112, false);
	generateBox(level, chunkBB, 6, 5, 2, 6, 5, 4, 113, 113, false);

	for (int x = 0; x <= 6; x++)
	{
		for (int z = 0; z <= 6; z++)
		{
			fillColumnDown(level, 112, 0, x, -1, z, chunkBB);
		}
	}

	return true;

    }

	generateBox(level, chunkBB, 0, 0, 0, width - 1, 1, depth - 1, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 2, 0, 6, 7, 6, 0, 0, false);
	generateBox(level, chunkBB, 0, 2, 0, 1, 6, 0, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 2, 6, 1, 6, 6, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 5, 2, 0, 6, 6, 0, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 5, 2, 6, 6, 6, 6, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 2, 0, 0, 6, 1, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 2, 5, 0, 6, 6, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 6, 2, 0, 6, 6, 1, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 6, 2, 5, 6, 6, 6, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 2, 6, 0, 4, 6, 0, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 2, 5, 0, 4, 5, 0, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 2, 6, 6, 4, 6, 6, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 2, 5, 6, 4, 5, 6, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 0, 6, 2, 0, 6, 4, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 5, 2, 0, 5, 4, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 6, 6, 2, 6, 6, 4, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 6, 5, 2, 6, 5, 4, Tile::netherFence->id, Tile::netherFence->id, false);
	for (int x = 0; x <= 6; x++)
		for (int z = 0; z <= 6; z++)
			fillColumnDown(level, Tile::netherBrick->id, 0, x, -1, z, chunkBB);
	return true;
}

// ===================== StairsRoom =====================
NetherBridgePieces::StairsRoom::StairsRoom(int genDepth, Random *random, BoundingBox *box, int direction) : NetherBridgePiece(genDepth)
{
    if(NetherBridgeRandomScope::active) {

	orientation = direction;
	boundingBox = box;

return;
    }

	orientation = direction;
	boundingBox = box;
}
void NetherBridgePieces::StairsRoom::addChildren(StructurePiece *startPiece, std::list<StructurePiece *> *pieces, Random *random)
{
    if(NetherBridgeRandomScope::active) {

	generateChildRight((StartPiece *) startPiece, pieces, random, 6, 2, false);

return;
    }

	generateChildRight((StartPiece *)startPiece, pieces, random, 6, 2, false);
}
NetherBridgePieces::StairsRoom *NetherBridgePieces::StairsRoom::createPiece(std::list<StructurePiece *> *pieces, Random *random, int footX, int footY, int footZ, int direction, int genDepth)
{
    if(NetherBridgeRandomScope::active) {

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -2, 0, 0, 7, 11, 7, direction);

	StartPiece *startPiece = NULL;	
	if(pieces != NULL) startPiece = ((NetherBridgePieces::StartPiece *) pieces->front());

    if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL)
	{
		delete box;
		return NULL;
	}

	return new StairsRoom(genDepth, random, box, direction);

    }

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -2, 0, 0, width, height, depth, direction);
	StartPiece *startPiece = NULL;
	if (pieces != NULL && !pieces->empty()) startPiece = ((NetherBridgePieces::StartPiece *)pieces->front());
	if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL) { delete box; return NULL; }
	return new StairsRoom(genDepth, random, box, direction);
}
bool NetherBridgePieces::StairsRoom::postProcess(Level *level, Random *random, BoundingBox *chunkBB)
{
    if(NetherBridgeRandomScope::active) {

	// floor
	generateBox(level, chunkBB, 0, 0, 0, 7 - 1, 1, 7 - 1, 112, 112, false);
	// room air
	generateBox(level, chunkBB, 0, 2, 0, 6, 10, 6, 0, 0, false);

	// walls
	generateBox(level, chunkBB, 0, 2, 0, 1, 8, 0, 112, 112, false);
	generateBox(level, chunkBB, 5, 2, 0, 6, 8, 0, 112, 112, false);
	generateBox(level, chunkBB, 0, 2, 1, 0, 8, 6, 112, 112, false);
	generateBox(level, chunkBB, 6, 2, 1, 6, 8, 6, 112, 112, false);
	generateBox(level, chunkBB, 1, 2, 6, 5, 8, 6, 112, 112, false);

	// wall decorations
	generateBox(level, chunkBB, 0, 3, 2, 0, 5, 4, 113, 113, false);
	generateBox(level, chunkBB, 6, 3, 2, 6, 5, 2, 113, 113, false);
	generateBox(level, chunkBB, 6, 3, 4, 6, 5, 4, 113, 113, false);

	// stair
	placeBlock(level, 112, 0, 5, 2, 5, chunkBB);
	generateBox(level, chunkBB, 4, 2, 5, 4, 3, 5, 112, 112, false);
	generateBox(level, chunkBB, 3, 2, 5, 3, 4, 5, 112, 112, false);
	generateBox(level, chunkBB, 2, 2, 5, 2, 5, 5, 112, 112, false);
	generateBox(level, chunkBB, 1, 2, 5, 1, 6, 5, 112, 112, false);

	// top floor
	generateBox(level, chunkBB, 1, 7, 1, 5, 7, 4, 112, 112, false);
	generateBox(level, chunkBB, 6, 8, 2, 6, 8, 4, 0, 0, false);

	// entries
	generateBox(level, chunkBB, 2, 6, 0, 4, 8, 0, 112, 112, false);
	generateBox(level, chunkBB, 2, 5, 0, 4, 5, 0, 113, 113, false);

	for (int x = 0; x <= 6; x++)
	{
		for (int z = 0; z <= 6; z++)
		{
			fillColumnDown(level, 112, 0, x, -1, z, chunkBB);
		}
	}

	return true;


    }

	generateBox(level, chunkBB, 0, 0, 0, width - 1, 1, depth - 1, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 2, 0, 6, 10, 6, 0, 0, false);
	generateBox(level, chunkBB, 0, 2, 0, 1, 8, 0, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 5, 2, 0, 6, 8, 0, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 2, 1, 0, 8, 6, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 6, 2, 1, 6, 8, 6, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 1, 2, 6, 5, 8, 6, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 3, 2, 0, 5, 4, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 6, 3, 2, 6, 5, 2, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 6, 3, 4, 6, 5, 4, Tile::netherFence->id, Tile::netherFence->id, false);
	placeBlock(level, Tile::netherBrick->id, 0, 5, 2, 5, chunkBB);
	generateBox(level, chunkBB, 4, 2, 5, 4, 3, 5, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 3, 2, 5, 3, 4, 5, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 2, 2, 5, 2, 5, 5, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 1, 2, 5, 1, 6, 5, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 1, 7, 1, 5, 7, 4, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 6, 8, 2, 6, 8, 4, 0, 0, false);
	generateBox(level, chunkBB, 2, 6, 0, 4, 8, 0, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 2, 5, 0, 4, 5, 0, Tile::netherFence->id, Tile::netherFence->id, false);
	for (int x = 0; x <= 6; x++)
		for (int z = 0; z <= 6; z++)
			fillColumnDown(level, Tile::netherBrick->id, 0, x, -1, z, chunkBB);
	return true;
}

// ===================== MonsterThrone =====================
NetherBridgePieces::MonsterThrone::MonsterThrone(int genDepth, Random *random, BoundingBox *box, int direction) : NetherBridgePiece(genDepth)
{
    if(NetherBridgeRandomScope::active) {

	orientation = direction;
	boundingBox = box;
	hasPlacedMobSpawner = false;

return;
    }

	orientation = direction;
	boundingBox = box;
	hasPlacedMobSpawner = false;
}
NetherBridgePieces::MonsterThrone *NetherBridgePieces::MonsterThrone::createPiece(std::list<StructurePiece *> *pieces, Random *random, int footX, int footY, int footZ, int direction, int genDepth)
{
    if(NetherBridgeRandomScope::active) {

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -2, 0, 0, 7, 8, 9, direction);

	StartPiece *startPiece = NULL;	
	if(pieces != NULL) startPiece = ((NetherBridgePieces::StartPiece *) pieces->front());

    if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL)
	{
		delete box;
		return NULL;
	}

	return new MonsterThrone(genDepth, random, box, direction);

    }

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -2, 0, 0, width, height, depth, direction);
	StartPiece *startPiece = NULL;
	if (pieces != NULL && !pieces->empty()) startPiece = ((NetherBridgePieces::StartPiece *)pieces->front());
	if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL) { delete box; return NULL; }
	return new MonsterThrone(genDepth, random, box, direction);
}
bool NetherBridgePieces::MonsterThrone::postProcess(Level *level, Random *random, BoundingBox *chunkBB)
{
    if(NetherBridgeRandomScope::active) {

	generateBox(level, chunkBB, 0, 2, 0, 6, 7, 7, 0, 0, false);

	// floors
	generateBox(level, chunkBB, 1, 0, 0, 5, 1, 7, 112, 112, false);
	generateBox(level, chunkBB, 1, 2, 1, 5, 2, 7, 112, 112, false);
	generateBox(level, chunkBB, 1, 3, 2, 5, 3, 7, 112, 112, false);
	generateBox(level, chunkBB, 1, 4, 3, 5, 4, 7, 112, 112, false);

	// rails
	generateBox(level, chunkBB, 1, 2, 0, 1, 4, 2, 112, 112, false);
	generateBox(level, chunkBB, 5, 2, 0, 5, 4, 2, 112, 112, false);
	generateBox(level, chunkBB, 1, 5, 2, 1, 5, 3, 112, 112, false);
	generateBox(level, chunkBB, 5, 5, 2, 5, 5, 3, 112, 112, false);
	generateBox(level, chunkBB, 0, 5, 3, 0, 5, 8, 112, 112, false);
	generateBox(level, chunkBB, 6, 5, 3, 6, 5, 8, 112, 112, false);
	generateBox(level, chunkBB, 1, 5, 8, 5, 5, 8, 112, 112, false);

	placeBlock(level, 113, 0, 1, 6, 3, chunkBB);
	placeBlock(level, 113, 0, 5, 6, 3, chunkBB);
	generateBox(level, chunkBB, 0, 6, 3, 0, 6, 8, 113, 113, false);
	generateBox(level, chunkBB, 6, 6, 3, 6, 6, 8, 113, 113, false);
	generateBox(level, chunkBB, 1, 6, 8, 5, 7, 8, 113, 113, false);
	generateBox(level, chunkBB, 2, 8, 8, 4, 8, 8, 113, 113, false);


	if (!hasPlacedMobSpawner)
	{
		int y = getWorldY(5), x = getWorldX(3, 5), z = getWorldZ(3, 5);
		if (chunkBB->isInside(x, y, z))
		{
			hasPlacedMobSpawner = true;
			const bool preserveEntity=level->getTileEntity(x,y,z)!=NULL;
            if(!preserveEntity) level->setTile(x,y,z,52);
			MobSpawnerTileEntity* entity = dynamic_cast<MobSpawnerTileEntity*>(level->getTileEntity(x,y,z));
			if (entity != NULL && !preserveEntity) entity->setEntityType(MobTypes::Blaze);
		}
	}

	for (int x = 0; x <= 6; x++)
	{
		for (int z = 0; z <= 6; z++)
		{
			fillColumnDown(level, 112, 0, x, -1, z, chunkBB);
		}
	}

	return true;

    }

	generateBox(level, chunkBB, 0, 2, 0, 6, 7, 7, 0, 0, false);
	generateBox(level, chunkBB, 1, 0, 0, 5, 1, 7, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 1, 2, 1, 5, 2, 7, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 1, 3, 2, 5, 3, 7, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 1, 4, 3, 5, 4, 7, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 1, 2, 0, 1, 4, 2, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 5, 2, 0, 5, 4, 2, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 1, 5, 2, 1, 5, 3, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 5, 5, 2, 5, 5, 3, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 5, 3, 0, 5, 8, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 6, 5, 3, 6, 5, 8, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 1, 5, 8, 5, 5, 8, Tile::netherBrick->id, Tile::netherBrick->id, false);
	placeBlock(level, Tile::netherFence->id, 0, 1, 6, 3, chunkBB);
	placeBlock(level, Tile::netherFence->id, 0, 5, 6, 3, chunkBB);
	generateBox(level, chunkBB, 0, 6, 3, 0, 6, 8, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 6, 6, 3, 6, 6, 8, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 1, 6, 8, 5, 7, 8, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 2, 8, 8, 4, 8, 8, Tile::netherFence->id, Tile::netherFence->id, false);
	if (!hasPlacedMobSpawner)
	{
		int y = getWorldY(5), x = getWorldX(3, 5), z = getWorldZ(3, 5);
		if (chunkBB->isInside(x, y, z))
		{
			level->setTile(x, y, z, Tile::mobSpawner->id);
			MobSpawnerTileEntity* spawner=dynamic_cast<MobSpawnerTileEntity*>(level->getTileEntity(x,y,z));
			if(spawner) { spawner->setEntityType(MobTypes::Blaze); hasPlacedMobSpawner=true; }
		}
	}
	for (int x = 0; x <= 6; x++)
		for (int z = 0; z <= 6; z++)
			fillColumnDown(level, Tile::netherBrick->id, 0, x, -1, z, chunkBB);
	return true;
}

// ===================== CastleEntrance =====================
NetherBridgePieces::CastleEntrance::CastleEntrance(int genDepth, Random *random, BoundingBox *box, int direction) : NetherBridgePiece(genDepth)
{
    if(NetherBridgeRandomScope::active) {

	orientation = direction;
	boundingBox = box;

return;
    }

	orientation = direction;
	boundingBox = box;
}
void NetherBridgePieces::CastleEntrance::addChildren(StructurePiece *startPiece, std::list<StructurePiece *> *pieces, Random *random)
{
    if(NetherBridgeRandomScope::active) {

	generateChildForward((StartPiece *) startPiece, pieces, random, 5, 3, true);

return;
    }

	generateChildForward((StartPiece *)startPiece, pieces, random, 5, 3, true);
}
NetherBridgePieces::CastleEntrance *NetherBridgePieces::CastleEntrance::createPiece(std::list<StructurePiece *> *pieces, Random *random, int footX, int footY, int footZ, int direction, int genDepth)
{
    if(NetherBridgeRandomScope::active) {

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -5, -3, 0, 13, 14, 13, direction);

	StartPiece *startPiece = NULL;	
	if(pieces != NULL) startPiece = ((NetherBridgePieces::StartPiece *) pieces->front());

    if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL)
	{
		delete box;
		return NULL;
	}

	return new CastleEntrance(genDepth, random, box, direction);

    }

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -5, -3, 0, width, height, depth, direction);
	StartPiece *startPiece = NULL;
	if (pieces != NULL && !pieces->empty()) startPiece = ((NetherBridgePieces::StartPiece *)pieces->front());
	if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL) { delete box; return NULL; }
	return new CastleEntrance(genDepth, random, box, direction);
}
bool NetherBridgePieces::CastleEntrance::postProcess(Level *level, Random *random, BoundingBox *chunkBB)
{
    if(NetherBridgeRandomScope::active) {

	// floor
	generateBox(level, chunkBB, 0, 3, 0, 12, 4, 12, 112, 112, false);
	// room air
	generateBox(level, chunkBB, 0, 5, 0, 12, 13, 12, 0, 0, false);

	// walls
	generateBox(level, chunkBB, 0, 5, 0, 1, 12, 12, 112, 112, false);
	generateBox(level, chunkBB, 11, 5, 0, 12, 12, 12, 112, 112, false);
	generateBox(level, chunkBB, 2, 5, 11, 4, 12, 12, 112, 112, false);
	generateBox(level, chunkBB, 8, 5, 11, 10, 12, 12, 112, 112, false);
	generateBox(level, chunkBB, 5, 9, 11, 7, 12, 12, 112, 112, false);
	generateBox(level, chunkBB, 2, 5, 0, 4, 12, 1, 112, 112, false);
	generateBox(level, chunkBB, 8, 5, 0, 10, 12, 1, 112, 112, false);
	generateBox(level, chunkBB, 5, 9, 0, 7, 12, 1, 112, 112, false);

	// roof
	generateBox(level, chunkBB, 2, 11, 2, 10, 12, 10, 112, 112, false);

	// entrance decoration
	generateBox(level, chunkBB, 5, 8, 0, 7, 8, 0, 113, 113, false);

	// wall decorations
	for (int i = 1; i <= 11; i += 2)
	{
		generateBox(level, chunkBB, i, 10, 0, i, 11, 0, 113, 113, false);
		generateBox(level, chunkBB, i, 10, 12, i, 11, 12, 113, 113, false);
		generateBox(level, chunkBB, 0, 10, i, 0, 11, i, 113, 113, false);
		generateBox(level, chunkBB, 12, 10, i, 12, 11, i, 113, 113, false);
		placeBlock(level, 112, 0, i, 13, 0, chunkBB);
		placeBlock(level, 112, 0, i, 13, 12, chunkBB);
		placeBlock(level, 112, 0, 0, 13, i, chunkBB);
		placeBlock(level, 112, 0, 12, 13, i, chunkBB);
		placeBlock(level, 113, 0, i + 1, 13, 0, chunkBB);
		placeBlock(level, 113, 0, i + 1, 13, 12, chunkBB);
		placeBlock(level, 113, 0, 0, 13, i + 1, chunkBB);
		placeBlock(level, 113, 0, 12, 13, i + 1, chunkBB);
	}
	placeBlock(level, 113, 0, 0, 13, 0, chunkBB);
	placeBlock(level, 113, 0, 0, 13, 12, chunkBB);
	placeBlock(level, 113, 0, 0, 13, 0, chunkBB);
	placeBlock(level, 113, 0, 12, 13, 0, chunkBB);

	// inside decorations
	for (int z = 3; z <= 9; z += 2)
	{
		generateBox(level, chunkBB, 1, 7, z, 1, 8, z, 113, 113, false);
		generateBox(level, chunkBB, 11, 7, z, 11, 8, z, 113, 113, false);
	}

	// supports
	generateBox(level, chunkBB, 4, 2, 0, 8, 2, 12, 112, 112, false);
	generateBox(level, chunkBB, 0, 2, 4, 12, 2, 8, 112, 112, false);

	generateBox(level, chunkBB, 4, 0, 0, 8, 1, 3, 112, 112, false);
	generateBox(level, chunkBB, 4, 0, 9, 8, 1, 12, 112, 112, false);
	generateBox(level, chunkBB, 0, 0, 4, 3, 1, 8, 112, 112, false);
	generateBox(level, chunkBB, 9, 0, 4, 12, 1, 8, 112, 112, false);

	for (int x = 4; x <= 8; x++)
	{
		for (int z = 0; z <= 2; z++)
		{
			fillColumnDown(level, 112, 0, x, -1, z, chunkBB);
			fillColumnDown(level, 112, 0, x, -1, 12 - z, chunkBB);
		}
	}
	for (int x = 0; x <= 2; x++)
	{
		for (int z = 4; z <= 8; z++)
		{
			fillColumnDown(level, 112, 0, x, -1, z, chunkBB);
			fillColumnDown(level, 112, 0, 12 - x, -1, z, chunkBB);
		}
	}

	// lava well
	generateBox(level, chunkBB, 5, 5, 5, 7, 5, 7, 112, 112, false);
	generateBox(level, chunkBB, 6, 1, 6, 6, 4, 6, 0, 0, false);
	placeBlock(level, 112, 0, 6, 0, 6, chunkBB);
	placeBlock(level, 10, 0, 6, 5, 6, chunkBB);
	// tick lava well
	int x = getWorldX(6, 6);
	int y = getWorldY(5);
	int z = getWorldZ(6, 6);
	if (chunkBB->isInside(x, y, z))
	{
		ReferenceNether::NativeFinitePopulationWorld world(level);
        world.tickSpring(NetherBridgeRandomScope::active,x,y,z);
	}


	return true;

    }

	generateBox(level, chunkBB, 0, 3, 0, 12, 4, 12, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 5, 0, 12, 13, 12, 0, 0, false);
	generateBox(level, chunkBB, 0, 5, 0, 1, 12, 12, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 11, 5, 0, 12, 12, 12, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 2, 5, 11, 4, 12, 12, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 8, 5, 11, 10, 12, 12, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 5, 9, 11, 7, 12, 12, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 2, 5, 0, 4, 12, 1, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 8, 5, 0, 10, 12, 1, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 5, 9, 0, 7, 12, 1, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 2, 11, 2, 10, 12, 10, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 5, 8, 0, 7, 8, 0, Tile::netherFence->id, Tile::netherFence->id, false);
	for (int i = 1; i <= 11; i += 2)
	{
		generateBox(level, chunkBB, i, 10, 0, i, 11, 0, Tile::netherFence->id, Tile::netherFence->id, false);
		generateBox(level, chunkBB, i, 10, 12, i, 11, 12, Tile::netherFence->id, Tile::netherFence->id, false);
		generateBox(level, chunkBB, 0, 10, i, 0, 11, i, Tile::netherFence->id, Tile::netherFence->id, false);
		generateBox(level, chunkBB, 12, 10, i, 12, 11, i, Tile::netherFence->id, Tile::netherFence->id, false);
		placeBlock(level, Tile::netherBrick->id, 0, i, 13, 0, chunkBB);
		placeBlock(level, Tile::netherBrick->id, 0, i, 13, 12, chunkBB);
		placeBlock(level, Tile::netherBrick->id, 0, 0, 13, i, chunkBB);
		placeBlock(level, Tile::netherBrick->id, 0, 12, 13, i, chunkBB);
	}
	for (int z = 3; z <= 9; z += 2)
	{
		generateBox(level, chunkBB, 1, 7, z, 1, 8, z, Tile::netherFence->id, Tile::netherFence->id, false);
		generateBox(level, chunkBB, 11, 7, z, 11, 8, z, Tile::netherFence->id, Tile::netherFence->id, false);
	}
	generateBox(level, chunkBB, 4, 2, 0, 8, 2, 12, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 2, 4, 12, 2, 8, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 4, 0, 0, 8, 1, 3, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 4, 0, 9, 8, 1, 12, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 0, 4, 3, 1, 8, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 9, 0, 4, 12, 1, 8, Tile::netherBrick->id, Tile::netherBrick->id, false);
	for (int x = 4; x <= 8; x++)
		for (int z = 0; z <= 2; z++)
		{
			fillColumnDown(level, Tile::netherBrick->id, 0, x, -1, z, chunkBB);
			fillColumnDown(level, Tile::netherBrick->id, 0, x, -1, 12 - z, chunkBB);
		}
	for (int x = 0; x <= 2; x++)
		for (int z = 4; z <= 8; z++)
		{
			fillColumnDown(level, Tile::netherBrick->id, 0, x, -1, z, chunkBB);
			fillColumnDown(level, Tile::netherBrick->id, 0, 12 - x, -1, z, chunkBB);
		}
	// lava well
	generateBox(level, chunkBB, 5, 5, 5, 7, 5, 7, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 6, 1, 6, 6, 4, 6, 0, 0, false);
	placeBlock(level, Tile::netherBrick->id, 0, 6, 0, 6, chunkBB);
	placeBlock(level, Tile::calmLava->id, 0, 6, 5, 6, chunkBB);
	return true;
}

// ===================== CastleStalkRoom =====================
NetherBridgePieces::CastleStalkRoom::CastleStalkRoom(int genDepth, Random *random, BoundingBox *box, int direction) : NetherBridgePiece(genDepth)
{
    if(NetherBridgeRandomScope::active) {

	orientation = direction;
	boundingBox = box;

return;
    }

	orientation = direction;
	boundingBox = box;
}
void NetherBridgePieces::CastleStalkRoom::addChildren(StructurePiece *startPiece, std::list<StructurePiece *> *pieces, Random *random)
{
    if(NetherBridgeRandomScope::active) {

	generateChildForward((StartPiece *) startPiece, pieces, random, 5, 3, true);
	generateChildForward((StartPiece *) startPiece, pieces, random, 5, 11, true);

return;
    }

	generateChildForward((StartPiece *)startPiece, pieces, random, 5, 3, true);
	generateChildForward((StartPiece *)startPiece, pieces, random, 5, 11, true);
}
NetherBridgePieces::CastleStalkRoom *NetherBridgePieces::CastleStalkRoom::createPiece(std::list<StructurePiece *> *pieces, Random *random, int footX, int footY, int footZ, int direction, int genDepth)
{
    if(NetherBridgeRandomScope::active) {

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -5, -3, 0, 13, 14, 13, direction);

	StartPiece *startPiece = NULL;	
	if(pieces != NULL) startPiece = ((NetherBridgePieces::StartPiece *) pieces->front());

    if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL)
	{
		delete box;
		return NULL;
	}

	return new CastleStalkRoom(genDepth, random, box, direction);

    }

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -5, -3, 0, width, height, depth, direction);
	StartPiece *startPiece = NULL;
	if (pieces != NULL && !pieces->empty()) startPiece = ((NetherBridgePieces::StartPiece *)pieces->front());
	if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL) { delete box; return NULL; }
	return new CastleStalkRoom(genDepth, random, box, direction);
}
bool NetherBridgePieces::CastleStalkRoom::postProcess(Level *level, Random *random, BoundingBox *chunkBB)
{
    if(NetherBridgeRandomScope::active) {

	// floor
	generateBox(level, chunkBB, 0, 3, 0, 12, 4, 12, 112, 112, false);
	// room air
	generateBox(level, chunkBB, 0, 5, 0, 12, 13, 12, 0, 0, false);

	// walls
	generateBox(level, chunkBB, 0, 5, 0, 1, 12, 12, 112, 112, false);
	generateBox(level, chunkBB, 11, 5, 0, 12, 12, 12, 112, 112, false);
	generateBox(level, chunkBB, 2, 5, 11, 4, 12, 12, 112, 112, false);
	generateBox(level, chunkBB, 8, 5, 11, 10, 12, 12, 112, 112, false);
	generateBox(level, chunkBB, 5, 9, 11, 7, 12, 12, 112, 112, false);
	generateBox(level, chunkBB, 2, 5, 0, 4, 12, 1, 112, 112, false);
	generateBox(level, chunkBB, 8, 5, 0, 10, 12, 1, 112, 112, false);
	generateBox(level, chunkBB, 5, 9, 0, 7, 12, 1, 112, 112, false);

	// roof
	generateBox(level, chunkBB, 2, 11, 2, 10, 12, 10, 112, 112, false);

	// wall decorations
	for (int i = 1; i <= 11; i += 2)
	{
		generateBox(level, chunkBB, i, 10, 0, i, 11, 0, 113, 113, false);
		generateBox(level, chunkBB, i, 10, 12, i, 11, 12, 113, 113, false);
		generateBox(level, chunkBB, 0, 10, i, 0, 11, i, 113, 113, false);
		generateBox(level, chunkBB, 12, 10, i, 12, 11, i, 113, 113, false);
		placeBlock(level, 112, 0, i, 13, 0, chunkBB);
		placeBlock(level, 112, 0, i, 13, 12, chunkBB);
		placeBlock(level, 112, 0, 0, 13, i, chunkBB);
		placeBlock(level, 112, 0, 12, 13, i, chunkBB);
		placeBlock(level, 113, 0, i + 1, 13, 0, chunkBB);
		placeBlock(level, 113, 0, i + 1, 13, 12, chunkBB);
		placeBlock(level, 113, 0, 0, 13, i + 1, chunkBB);
		placeBlock(level, 113, 0, 12, 13, i + 1, chunkBB);
	}
	placeBlock(level, 113, 0, 0, 13, 0, chunkBB);
	placeBlock(level, 113, 0, 0, 13, 12, chunkBB);
	placeBlock(level, 113, 0, 0, 13, 0, chunkBB);
	placeBlock(level, 113, 0, 12, 13, 0, chunkBB);

	// inside decorations
	for (int z = 3; z <= 9; z += 2)
	{
		generateBox(level, chunkBB, 1, 7, z, 1, 8, z, 113, 113, false);
		generateBox(level, chunkBB, 11, 7, z, 11, 8, z, 113, 113, false);
	}

	// inside stair
	int stairOrientation = getOrientationData(114, 3);
	for (int i = 0; i <= 6; i++)
	{
		int z = i + 4;
		for (int x = 5; x <= 7; x++)
		{
			placeBlock(level, 114, stairOrientation, x, 5 + i, z, chunkBB);
		}
		if (z >= 5 && z <= 8)
		{
			generateBox(level, chunkBB, 5, 5, z, 7, i + 4, z, 112, 112, false);
		}
		else if (z >= 9 && z <= 10)
		{
			generateBox(level, chunkBB, 5, 8, z, 7, i + 4, z, 112, 112, false);
		}
		if (i >= 1)
		{
			generateBox(level, chunkBB, 5, 6 + i, z, 7, 9 + i, z, 0, 0, false);
		}
	}
	for (int x = 5; x <= 7; x++)
	{
		placeBlock(level, 114, stairOrientation, x, 12, 11, chunkBB);
	}
	generateBox(level, chunkBB, 5, 6, 7, 5, 7, 7, 113, 113, false);
	generateBox(level, chunkBB, 7, 6, 7, 7, 7, 7, 113, 113, false);
	generateBox(level, chunkBB, 5, 13, 12, 7, 13, 12, 0, 0, false);

	// farmland catwalks
	generateBox(level, chunkBB, 2, 5, 2, 3, 5, 3, 112, 112, false);
	generateBox(level, chunkBB, 2, 5, 9, 3, 5, 10, 112, 112, false);
	generateBox(level, chunkBB, 2, 5, 4, 2, 5, 8, 112, 112, false);
	generateBox(level, chunkBB, 9, 5, 2, 10, 5, 3, 112, 112, false);
	generateBox(level, chunkBB, 9, 5, 9, 10, 5, 10, 112, 112, false);
	generateBox(level, chunkBB, 10, 5, 4, 10, 5, 8, 112, 112, false);
	int eastOrientation = getOrientationData(114, 0);
	int westOrientation = getOrientationData(114, 1);
	placeBlock(level, 114, westOrientation, 4, 5, 2, chunkBB);
	placeBlock(level, 114, westOrientation, 4, 5, 3, chunkBB);
	placeBlock(level, 114, westOrientation, 4, 5, 9, chunkBB);
	placeBlock(level, 114, westOrientation, 4, 5, 10, chunkBB);
	placeBlock(level, 114, eastOrientation, 8, 5, 2, chunkBB);
	placeBlock(level, 114, eastOrientation, 8, 5, 3, chunkBB);
	placeBlock(level, 114, eastOrientation, 8, 5, 9, chunkBB);
	placeBlock(level, 114, eastOrientation, 8, 5, 10, chunkBB);

	// farmlands
	generateBox(level, chunkBB, 3, 4, 4, 4, 4, 8, 88, 88, false);
	generateBox(level, chunkBB, 8, 4, 4, 9, 4, 8, 88, 88, false);
	generateBox(level, chunkBB, 3, 5, 4, 4, 5, 8, 115, 115, false);
	generateBox(level, chunkBB, 8, 5, 4, 9, 5, 8, 115, 115, false);

	// supports
	generateBox(level, chunkBB, 4, 2, 0, 8, 2, 12, 112, 112, false);
	generateBox(level, chunkBB, 0, 2, 4, 12, 2, 8, 112, 112, false);

	generateBox(level, chunkBB, 4, 0, 0, 8, 1, 3, 112, 112, false);
	generateBox(level, chunkBB, 4, 0, 9, 8, 1, 12, 112, 112, false);
	generateBox(level, chunkBB, 0, 0, 4, 3, 1, 8, 112, 112, false);
	generateBox(level, chunkBB, 9, 0, 4, 12, 1, 8, 112, 112, false);

	for (int x = 4; x <= 8; x++)
	{
		for (int z = 0; z <= 2; z++)
		{
			fillColumnDown(level, 112, 0, x, -1, z, chunkBB);
			fillColumnDown(level, 112, 0, x, -1, 12 - z, chunkBB);
		}
	}
	for (int x = 0; x <= 2; x++)
	{
		for (int z = 4; z <= 8; z++)
		{
			fillColumnDown(level, 112, 0, x, -1, z, chunkBB);
			fillColumnDown(level, 112, 0, 12 - x, -1, z, chunkBB);
		}
	}

	return true;


    }

	generateBox(level, chunkBB, 0, 3, 0, 12, 4, 12, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 5, 0, 12, 13, 12, 0, 0, false);
	generateBox(level, chunkBB, 0, 5, 0, 1, 12, 12, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 11, 5, 0, 12, 12, 12, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 2, 5, 11, 4, 12, 12, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 8, 5, 11, 10, 12, 12, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 5, 9, 11, 7, 12, 12, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 2, 5, 0, 4, 12, 1, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 8, 5, 0, 10, 12, 1, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 5, 9, 0, 7, 12, 1, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 2, 11, 2, 10, 12, 10, Tile::netherBrick->id, Tile::netherBrick->id, false);
	for (int i = 1; i <= 11; i += 2)
	{
		generateBox(level, chunkBB, i, 10, 0, i, 11, 0, Tile::netherFence->id, Tile::netherFence->id, false);
		generateBox(level, chunkBB, i, 10, 12, i, 11, 12, Tile::netherFence->id, Tile::netherFence->id, false);
		generateBox(level, chunkBB, 0, 10, i, 0, 11, i, Tile::netherFence->id, Tile::netherFence->id, false);
		generateBox(level, chunkBB, 12, 10, i, 12, 11, i, Tile::netherFence->id, Tile::netherFence->id, false);
	}
	for (int z = 3; z <= 9; z += 2)
	{
		generateBox(level, chunkBB, 1, 7, z, 1, 8, z, Tile::netherFence->id, Tile::netherFence->id, false);
		generateBox(level, chunkBB, 11, 7, z, 11, 8, z, Tile::netherFence->id, Tile::netherFence->id, false);
	}
	int stairOrientation = getOrientationData(Tile::stairs_netherBricks->id, 3);
	for (int i = 0; i <= 6; i++)
	{
		int z = i + 4;
		for (int x = 5; x <= 7; x++)
			placeBlock(level, Tile::stairs_netherBricks->id, stairOrientation, x, 5 + i, z, chunkBB);
		if (z >= 5 && z <= 8) generateBox(level, chunkBB, 5, 5, z, 7, i + 4, z, Tile::netherBrick->id, Tile::netherBrick->id, false);
		else if (z >= 9 && z <= 10) generateBox(level, chunkBB, 5, 8, z, 7, i + 4, z, Tile::netherBrick->id, Tile::netherBrick->id, false);
		if (i >= 1) generateBox(level, chunkBB, 5, 6 + i, z, 7, 9 + i, z, 0, 0, false);
	}
	for (int x = 5; x <= 7; x++) placeBlock(level, Tile::stairs_netherBricks->id, stairOrientation, x, 12, 11, chunkBB);
	generateBox(level, chunkBB, 5, 6, 7, 5, 7, 7, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 7, 6, 7, 7, 7, 7, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 5, 13, 12, 7, 13, 12, 0, 0, false);
	generateBox(level, chunkBB, 2, 5, 2, 3, 5, 3, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 2, 5, 9, 3, 5, 10, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 2, 5, 4, 2, 5, 8, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 9, 5, 2, 10, 5, 3, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 9, 5, 9, 10, 5, 10, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 10, 5, 4, 10, 5, 8, Tile::netherBrick->id, Tile::netherBrick->id, false);
	int eastOrientation = getOrientationData(Tile::stairs_netherBricks->id, 0);
	int westOrientation = getOrientationData(Tile::stairs_netherBricks->id, 1);
	placeBlock(level, Tile::stairs_netherBricks->id, westOrientation, 4, 5, 2, chunkBB);
	placeBlock(level, Tile::stairs_netherBricks->id, westOrientation, 4, 5, 3, chunkBB);
	placeBlock(level, Tile::stairs_netherBricks->id, westOrientation, 4, 5, 9, chunkBB);
	placeBlock(level, Tile::stairs_netherBricks->id, westOrientation, 4, 5, 10, chunkBB);
	placeBlock(level, Tile::stairs_netherBricks->id, eastOrientation, 8, 5, 2, chunkBB);
	placeBlock(level, Tile::stairs_netherBricks->id, eastOrientation, 8, 5, 3, chunkBB);
	placeBlock(level, Tile::stairs_netherBricks->id, eastOrientation, 8, 5, 9, chunkBB);
	placeBlock(level, Tile::stairs_netherBricks->id, eastOrientation, 8, 5, 10, chunkBB);
	generateBox(level, chunkBB, 3, 4, 4, 4, 4, 8, Tile::hellSand->id, Tile::hellSand->id, false);
	generateBox(level, chunkBB, 8, 4, 4, 9, 4, 8, Tile::hellSand->id, Tile::hellSand->id, false);
	generateBox(level, chunkBB, 3, 5, 4, 4, 5, 8, Tile::netherStalk->id, Tile::netherStalk->id, false);
	generateBox(level, chunkBB, 8, 5, 4, 9, 5, 8, Tile::netherStalk->id, Tile::netherStalk->id, false);
	generateBox(level, chunkBB, 4, 2, 0, 8, 2, 12, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 2, 4, 12, 2, 8, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 4, 0, 0, 8, 1, 3, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 4, 0, 9, 8, 1, 12, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 0, 4, 3, 1, 8, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 9, 0, 4, 12, 1, 8, Tile::netherBrick->id, Tile::netherBrick->id, false);
	for (int x = 4; x <= 8; x++)
		for (int z = 0; z <= 2; z++)
		{
			fillColumnDown(level, Tile::netherBrick->id, 0, x, -1, z, chunkBB);
			fillColumnDown(level, Tile::netherBrick->id, 0, x, -1, 12 - z, chunkBB);
		}
	for (int x = 0; x <= 2; x++)
		for (int z = 4; z <= 8; z++)
		{
			fillColumnDown(level, Tile::netherBrick->id, 0, x, -1, z, chunkBB);
			fillColumnDown(level, Tile::netherBrick->id, 0, 12 - x, -1, z, chunkBB);
		}
	return true;
}

// ===================== CastleSmallCorridorPiece =====================
NetherBridgePieces::CastleSmallCorridorPiece::CastleSmallCorridorPiece(int genDepth, Random *random, BoundingBox *box, int direction) : NetherBridgePiece(genDepth)
{
    if(NetherBridgeRandomScope::active) {

	orientation = direction;
	boundingBox = box;

return;
    }

	orientation = direction;
	boundingBox = box;
}
void NetherBridgePieces::CastleSmallCorridorPiece::addChildren(StructurePiece *startPiece, std::list<StructurePiece *> *pieces, Random *random)
{
    if(NetherBridgeRandomScope::active) {

	generateChildForward((StartPiece *) startPiece, pieces, random, 1, 0, true);

return;
    }

	generateChildForward((StartPiece *)startPiece, pieces, random, 1, 0, true);
}
NetherBridgePieces::CastleSmallCorridorPiece *NetherBridgePieces::CastleSmallCorridorPiece::createPiece(std::list<StructurePiece *> *pieces, Random *random, int footX, int footY, int footZ, int direction, int genDepth)
{
    if(NetherBridgeRandomScope::active) {


	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -1, 0, 0, 5, 7, 5, direction);

	StartPiece *startPiece = NULL;	
	if(pieces != NULL) startPiece = ((NetherBridgePieces::StartPiece *) pieces->front());

    if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL)
	{
		delete box;
		return NULL;
	}

	return new CastleSmallCorridorPiece(genDepth, random, box, direction);

    }

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -1, 0, 0, width, height, depth, direction);
	StartPiece *startPiece = NULL;
	if (pieces != NULL && !pieces->empty()) startPiece = ((NetherBridgePieces::StartPiece *)pieces->front());
	if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL) { delete box; return NULL; }
	return new CastleSmallCorridorPiece(genDepth, random, box, direction);
}
bool NetherBridgePieces::CastleSmallCorridorPiece::postProcess(Level *level, Random *random, BoundingBox *chunkBB)
{
    if(NetherBridgeRandomScope::active) {

	// floor
	generateBox(level, chunkBB, 0, 0, 0, 4, 1, 4, 112, 112, false);
	// room air
	generateBox(level, chunkBB, 0, 2, 0, 4, 5, 4, 0, 0, false);

	// walls
	generateBox(level, chunkBB, 0, 2, 0, 0, 5, 4, 112, 112, false);
	generateBox(level, chunkBB, 4, 2, 0, 4, 5, 4, 112, 112, false);
	generateBox(level, chunkBB, 0, 3, 1, 0, 4, 1, 113, 113, false);
	generateBox(level, chunkBB, 0, 3, 3, 0, 4, 3, 113, 113, false);
	generateBox(level, chunkBB, 4, 3, 1, 4, 4, 1, 113, 113, false);
	generateBox(level, chunkBB, 4, 3, 3, 4, 4, 3, 113, 113, false);

	// roof
	generateBox(level, chunkBB, 0, 6, 0, 4, 6, 4, 112, 112, false);

	// supports
	for (int x = 0; x <= 4; x++)
	{
		for (int z = 0; z <= 4; z++)
		{
			fillColumnDown(level, 112, 0, x, -1, z, chunkBB);
		}
	}

	return true;

    }

	generateBox(level, chunkBB, 0, 0, 0, 4, 1, 4, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 2, 0, 4, 5, 4, 0, 0, false);
	generateBox(level, chunkBB, 0, 2, 0, 0, 5, 4, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 4, 2, 0, 4, 5, 4, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 3, 1, 0, 4, 1, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 0, 3, 3, 0, 4, 3, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 4, 3, 1, 4, 4, 1, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 4, 3, 3, 4, 4, 3, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 0, 6, 0, 4, 6, 4, Tile::netherBrick->id, Tile::netherBrick->id, false);
	for (int x = 0; x <= 4; x++)
		for (int z = 0; z <= 4; z++)
			fillColumnDown(level, Tile::netherBrick->id, 0, x, -1, z, chunkBB);
	return true;
}

// ===================== CastleSmallCorridorCrossingPiece =====================
NetherBridgePieces::CastleSmallCorridorCrossingPiece::CastleSmallCorridorCrossingPiece(int genDepth, Random *random, BoundingBox *box, int direction) : NetherBridgePiece(genDepth)
{
    if(NetherBridgeRandomScope::active) {

	orientation = direction;
	boundingBox = box;

return;
    }

	orientation = direction;
	boundingBox = box;
}
void NetherBridgePieces::CastleSmallCorridorCrossingPiece::addChildren(StructurePiece *startPiece, std::list<StructurePiece *> *pieces, Random *random)
{
    if(NetherBridgeRandomScope::active) {

	generateChildForward((StartPiece *) startPiece, pieces, random, 1, 0, true);
	generateChildLeft((StartPiece *) startPiece, pieces, random, 0, 1, true);
	generateChildRight((StartPiece *) startPiece, pieces, random, 0, 1, true);

return;
    }

	generateChildForward((StartPiece *)startPiece, pieces, random, 1, 0, true);
	generateChildLeft((StartPiece *)startPiece, pieces, random, 0, 1, true);
	generateChildRight((StartPiece *)startPiece, pieces, random, 0, 1, true);
}
NetherBridgePieces::CastleSmallCorridorCrossingPiece *NetherBridgePieces::CastleSmallCorridorCrossingPiece::createPiece(std::list<StructurePiece *> *pieces, Random *random, int footX, int footY, int footZ, int direction, int genDepth)
{
    if(NetherBridgeRandomScope::active) {

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -1, 0, 0, 5, 7, 5, direction);

	StartPiece *startPiece = NULL;	
	if(pieces != NULL) startPiece = ((NetherBridgePieces::StartPiece *) pieces->front());

    if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL)
	{
		delete box;
		return NULL;
	}

	return new CastleSmallCorridorCrossingPiece(genDepth, random, box, direction);

    }

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -1, 0, 0, width, height, depth, direction);
	StartPiece *startPiece = NULL;
	if (pieces != NULL && !pieces->empty()) startPiece = ((NetherBridgePieces::StartPiece *)pieces->front());
	if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL) { delete box; return NULL; }
	return new CastleSmallCorridorCrossingPiece(genDepth, random, box, direction);
}
bool NetherBridgePieces::CastleSmallCorridorCrossingPiece::postProcess(Level *level, Random *random, BoundingBox *chunkBB)
{
    if(NetherBridgeRandomScope::active) {

	// floor
	generateBox(level, chunkBB, 0, 0, 0, 4, 1, 4, 112, 112, false);
	// room air
	generateBox(level, chunkBB, 0, 2, 0, 4, 5, 4, 0, 0, false);

	// walls
	generateBox(level, chunkBB, 0, 2, 0, 0, 5, 0, 112, 112, false);
	generateBox(level, chunkBB, 4, 2, 0, 4, 5, 0, 112, 112, false);
	generateBox(level, chunkBB, 0, 2, 4, 0, 5, 4, 112, 112, false);
	generateBox(level, chunkBB, 4, 2, 4, 4, 5, 4, 112, 112, false);

	// roof
	generateBox(level, chunkBB, 0, 6, 0, 4, 6, 4, 112, 112, false);

	// supports
	for (int x = 0; x <= 4; x++)
	{
		for (int z = 0; z <= 4; z++)
		{
			fillColumnDown(level, 112, 0, x, -1, z, chunkBB);
		}
	}

	return true;

    }

	generateBox(level, chunkBB, 0, 0, 0, 4, 1, 4, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 2, 0, 4, 5, 4, 0, 0, false);
	generateBox(level, chunkBB, 0, 2, 0, 0, 5, 0, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 4, 2, 0, 4, 5, 0, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 2, 4, 0, 5, 4, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 4, 2, 4, 4, 5, 4, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 6, 0, 4, 6, 4, Tile::netherBrick->id, Tile::netherBrick->id, false);
	for (int x = 0; x <= 4; x++)
		for (int z = 0; z <= 4; z++)
			fillColumnDown(level, Tile::netherBrick->id, 0, x, -1, z, chunkBB);
	return true;
}

// ===================== CastleSmallCorridorRightTurnPiece =====================
NetherBridgePieces::CastleSmallCorridorRightTurnPiece::CastleSmallCorridorRightTurnPiece(int genDepth, Random *random, BoundingBox *box, int direction) : NetherBridgePiece(genDepth)
{
    if(NetherBridgeRandomScope::active) {

	orientation = direction;
	boundingBox = box;

return;
    }

	orientation = direction;
	boundingBox = box;
}
void NetherBridgePieces::CastleSmallCorridorRightTurnPiece::addChildren(StructurePiece *startPiece, std::list<StructurePiece *> *pieces, Random *random)
{
    if(NetherBridgeRandomScope::active) {

	generateChildRight((StartPiece *) startPiece, pieces, random, 0, 1, true);

return;
    }

	generateChildRight((StartPiece *)startPiece, pieces, random, 0, 1, true);
}
NetherBridgePieces::CastleSmallCorridorRightTurnPiece *NetherBridgePieces::CastleSmallCorridorRightTurnPiece::createPiece(std::list<StructurePiece *> *pieces, Random *random, int footX, int footY, int footZ, int direction, int genDepth)
{
    if(NetherBridgeRandomScope::active) {

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -1, 0, 0, 5, 7, 5, direction);

	StartPiece *startPiece = NULL;	
	if(pieces != NULL) startPiece = ((NetherBridgePieces::StartPiece *) pieces->front());

    if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL)
	{
		delete box;
		return NULL;
	}

	return new CastleSmallCorridorRightTurnPiece(genDepth, random, box, direction);

    }

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -1, 0, 0, width, height, depth, direction);
	StartPiece *startPiece = NULL;
	if (pieces != NULL && !pieces->empty()) startPiece = ((NetherBridgePieces::StartPiece *)pieces->front());
	if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL) { delete box; return NULL; }
	return new CastleSmallCorridorRightTurnPiece(genDepth, random, box, direction);
}
bool NetherBridgePieces::CastleSmallCorridorRightTurnPiece::postProcess(Level *level, Random *random, BoundingBox *chunkBB)
{
    if(NetherBridgeRandomScope::active) {

	// floor
	generateBox(level, chunkBB, 0, 0, 0, 4, 1, 4, 112, 112, false);
	// room air
	generateBox(level, chunkBB, 0, 2, 0, 4, 5, 4, 0, 0, false);

	// walls
	generateBox(level, chunkBB, 0, 2, 0, 0, 5, 4, 112, 112, false);
	generateBox(level, chunkBB, 0, 3, 1, 0, 4, 1, 113, 113, false);
	generateBox(level, chunkBB, 0, 3, 3, 0, 4, 3, 113, 113, false);

	generateBox(level, chunkBB, 4, 2, 0, 4, 5, 0, 112, 112, false);

	generateBox(level, chunkBB, 1, 2, 4, 4, 5, 4, 112, 112, false);
	generateBox(level, chunkBB, 1, 3, 4, 1, 4, 4, 113, 112, false);
	generateBox(level, chunkBB, 3, 3, 4, 3, 4, 4, 113, 112, false);

	// roof
	generateBox(level, chunkBB, 0, 6, 0, 4, 6, 4, 112, 112, false);

	// supports
	for (int x = 0; x <= 4; x++)
	{
		for (int z = 0; z <= 4; z++)
		{
			fillColumnDown(level, 112, 0, x, -1, z, chunkBB);
		}
	}

	return true;

    }

	generateBox(level, chunkBB, 0, 0, 0, 4, 1, 4, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 2, 0, 4, 5, 4, 0, 0, false);
	generateBox(level, chunkBB, 0, 2, 0, 0, 5, 4, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 3, 1, 0, 4, 1, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 0, 3, 3, 0, 4, 3, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 4, 2, 0, 4, 5, 0, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 1, 2, 4, 4, 5, 4, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 1, 3, 4, 1, 4, 4, Tile::netherFence->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 3, 3, 4, 3, 4, 4, Tile::netherFence->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 6, 0, 4, 6, 4, Tile::netherBrick->id, Tile::netherBrick->id, false);
	for (int x = 0; x <= 4; x++)
		for (int z = 0; z <= 4; z++)
			fillColumnDown(level, Tile::netherBrick->id, 0, x, -1, z, chunkBB);
	return true;
}

// ===================== CastleSmallCorridorLeftTurnPiece =====================
NetherBridgePieces::CastleSmallCorridorLeftTurnPiece::CastleSmallCorridorLeftTurnPiece(int genDepth, Random *random, BoundingBox *box, int direction) : NetherBridgePiece(genDepth)
{
    if(NetherBridgeRandomScope::active) {

	orientation = direction;
	boundingBox = box;

return;
    }

	orientation = direction;
	boundingBox = box;
}
void NetherBridgePieces::CastleSmallCorridorLeftTurnPiece::addChildren(StructurePiece *startPiece, std::list<StructurePiece *> *pieces, Random *random)
{
    if(NetherBridgeRandomScope::active) {

	generateChildLeft((StartPiece *) startPiece, pieces, random, 0, 1, true);

return;
    }

	generateChildLeft((StartPiece *)startPiece, pieces, random, 0, 1, true);
}
NetherBridgePieces::CastleSmallCorridorLeftTurnPiece *NetherBridgePieces::CastleSmallCorridorLeftTurnPiece::createPiece(std::list<StructurePiece *> *pieces, Random *random, int footX, int footY, int footZ, int direction, int genDepth)
{
    if(NetherBridgeRandomScope::active) {

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -1, 0, 0, 5, 7, 5, direction);

	StartPiece *startPiece = NULL;	
	if(pieces != NULL) startPiece = ((NetherBridgePieces::StartPiece *) pieces->front());

    if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL)
	{
		delete box;
		return NULL;
	}

	return new CastleSmallCorridorLeftTurnPiece(genDepth, random, box, direction);

    }

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -1, 0, 0, width, height, depth, direction);
	StartPiece *startPiece = NULL;
	if (pieces != NULL && !pieces->empty()) startPiece = ((NetherBridgePieces::StartPiece *)pieces->front());
	if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL) { delete box; return NULL; }
	return new CastleSmallCorridorLeftTurnPiece(genDepth, random, box, direction);
}
bool NetherBridgePieces::CastleSmallCorridorLeftTurnPiece::postProcess(Level *level, Random *random, BoundingBox *chunkBB)
{
    if(NetherBridgeRandomScope::active) {

	// floor
	generateBox(level, chunkBB, 0, 0, 0, 4, 1, 4, 112, 112, false);
	// room air
	generateBox(level, chunkBB, 0, 2, 0, 4, 5, 4, 0, 0, false);

	// walls
	generateBox(level, chunkBB, 4, 2, 0, 4, 5, 4, 112, 112, false);
	generateBox(level, chunkBB, 4, 3, 1, 4, 4, 1, 113, 113, false);
	generateBox(level, chunkBB, 4, 3, 3, 4, 4, 3, 113, 113, false);

	generateBox(level, chunkBB, 0, 2, 0, 0, 5, 0, 112, 112, false);

	generateBox(level, chunkBB, 0, 2, 4, 3, 5, 4, 112, 112, false);
	generateBox(level, chunkBB, 1, 3, 4, 1, 4, 4, 113, 112, false);
	generateBox(level, chunkBB, 3, 3, 4, 3, 4, 4, 113, 112, false);

	// roof
	generateBox(level, chunkBB, 0, 6, 0, 4, 6, 4, 112, 112, false);

	// supports
	for (int x = 0; x <= 4; x++)
	{
		for (int z = 0; z <= 4; z++)
		{
			fillColumnDown(level, 112, 0, x, -1, z, chunkBB);
		}
	}

	return true;

    }

	generateBox(level, chunkBB, 0, 0, 0, 4, 1, 4, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 2, 0, 4, 5, 4, 0, 0, false);
	generateBox(level, chunkBB, 4, 2, 0, 4, 5, 4, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 4, 3, 1, 4, 4, 1, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 4, 3, 3, 4, 4, 3, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 0, 2, 0, 0, 5, 0, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 2, 4, 3, 5, 4, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 1, 3, 4, 1, 4, 4, Tile::netherFence->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 3, 3, 4, 3, 4, 4, Tile::netherFence->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 6, 0, 4, 6, 4, Tile::netherBrick->id, Tile::netherBrick->id, false);
	for (int x = 0; x <= 4; x++)
		for (int z = 0; z <= 4; z++)
			fillColumnDown(level, Tile::netherBrick->id, 0, x, -1, z, chunkBB);
	return true;
}

// ===================== CastleCorridorStairsPiece =====================
NetherBridgePieces::CastleCorridorStairsPiece::CastleCorridorStairsPiece(int genDepth, Random *random, BoundingBox *box, int direction) : NetherBridgePiece(genDepth)
{
    if(NetherBridgeRandomScope::active) {

	orientation = direction;
	boundingBox = box;

return;
    }

	orientation = direction;
	boundingBox = box;
}
void NetherBridgePieces::CastleCorridorStairsPiece::addChildren(StructurePiece *startPiece, std::list<StructurePiece *> *pieces, Random *random)
{
    if(NetherBridgeRandomScope::active) {

	generateChildForward((StartPiece *) startPiece, pieces, random, 1, 0, true);

return;
    }

	generateChildForward((StartPiece *)startPiece, pieces, random, 1, 0, true);
}
NetherBridgePieces::CastleCorridorStairsPiece *NetherBridgePieces::CastleCorridorStairsPiece::createPiece(std::list<StructurePiece *> *pieces, Random *random, int footX, int footY, int footZ, int direction, int genDepth)
{
    if(NetherBridgeRandomScope::active) {

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -1, -7, 0, 5, 14, 10, direction);

	StartPiece *startPiece = NULL;	
	if(pieces != NULL) startPiece = ((NetherBridgePieces::StartPiece *) pieces->front());

    if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL)
	{
		delete box;
		return NULL;
	}

	return new CastleCorridorStairsPiece(genDepth, random, box, direction);

    }

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -1, -7, 0, width, height, depth, direction);
	StartPiece *startPiece = NULL;
	if (pieces != NULL && !pieces->empty()) startPiece = ((NetherBridgePieces::StartPiece *)pieces->front());
	if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL) { delete box; return NULL; }
	return new CastleCorridorStairsPiece(genDepth, random, box, direction);
}
bool NetherBridgePieces::CastleCorridorStairsPiece::postProcess(Level *level, Random *random, BoundingBox *chunkBB)
{
    if(NetherBridgeRandomScope::active) {

	// generate stairs
	int stairsData = getOrientationData(114, 2);
	for (int step = 0; step <= 9; step++)
	{
		int floor = std::max(1, 7 - step);
		int roof = std::min(std::max(floor + 5, 14 - step), 13);
		int z = step;

		// floor
		generateBox(level, chunkBB, 0, 0, z, 4, floor, z, 112, 112, false);
		// room air
		generateBox(level, chunkBB, 1, floor + 1, z, 3, roof - 1, z, 0, 0, false);
		if (step <= 6)
		{
			placeBlock(level, 114, stairsData, 1, floor + 1, z, chunkBB);
			placeBlock(level, 114, stairsData, 2, floor + 1, z, chunkBB);
			placeBlock(level, 114, stairsData, 3, floor + 1, z, chunkBB);
		}
		// roof
		generateBox(level, chunkBB, 0, roof, z, 4, roof, z, 112, 112, false);
		// walls
		generateBox(level, chunkBB, 0, floor + 1, z, 0, roof - 1, z, 112, 112, false);
		generateBox(level, chunkBB, 4, floor + 1, z, 4, roof - 1, z, 112, 112, false);
		if ((step & 1) == 0)
		{
			generateBox(level, chunkBB, 0, floor + 2, z, 0, floor + 3, z, 113, 113, false);
			generateBox(level, chunkBB, 4, floor + 2, z, 4, floor + 3, z, 113, 113, false);
		}

		// supports
		for (int x = 0; x <= 4; x++)
		{
			fillColumnDown(level, 112, 0, x, -1, z, chunkBB);
		}
	}


	return true;

    }

	int stairsData = getOrientationData(Tile::stairs_netherBricks->id, 2);
	for (int step = 0; step <= 9; step++)
	{
		int floor = (7 - step > 1 ? 7 - step : 1);
		int roof = (14 - step < 13 ? 14 - step : 13);
		if (floor + 5 > roof) roof = floor + 5;
		if (roof > 13) roof = 13;
		int z = step;
		generateBox(level, chunkBB, 0, 0, z, 4, floor, z, Tile::netherBrick->id, Tile::netherBrick->id, false);
		generateBox(level, chunkBB, 1, floor + 1, z, 3, roof - 1, z, 0, 0, false);
		if (step <= 6)
		{
			placeBlock(level, Tile::stairs_netherBricks->id, stairsData, 1, floor + 1, z, chunkBB);
			placeBlock(level, Tile::stairs_netherBricks->id, stairsData, 2, floor + 1, z, chunkBB);
			placeBlock(level, Tile::stairs_netherBricks->id, stairsData, 3, floor + 1, z, chunkBB);
		}
		generateBox(level, chunkBB, 0, roof, z, 4, roof, z, Tile::netherBrick->id, Tile::netherBrick->id, false);
		generateBox(level, chunkBB, 0, floor + 1, z, 0, roof - 1, z, Tile::netherBrick->id, Tile::netherBrick->id, false);
		generateBox(level, chunkBB, 4, floor + 1, z, 4, roof - 1, z, Tile::netherBrick->id, Tile::netherBrick->id, false);
		if ((step & 1) == 0)
		{
			generateBox(level, chunkBB, 0, floor + 2, z, 0, floor + 3, z, Tile::netherFence->id, Tile::netherFence->id, false);
			generateBox(level, chunkBB, 4, floor + 2, z, 4, floor + 3, z, Tile::netherFence->id, Tile::netherFence->id, false);
		}
		for (int x = 0; x <= 4; x++)
			fillColumnDown(level, Tile::netherBrick->id, 0, x, -1, z, chunkBB);
	}
	return true;
}

// ===================== CastleCorridorTBalconyPiece =====================
NetherBridgePieces::CastleCorridorTBalconyPiece::CastleCorridorTBalconyPiece(int genDepth, Random *random, BoundingBox *box, int direction) : NetherBridgePiece(genDepth)
{
    if(NetherBridgeRandomScope::active) {

	orientation = direction;
	boundingBox = box;

return;
    }

	orientation = direction;
	boundingBox = box;
}
void NetherBridgePieces::CastleCorridorTBalconyPiece::addChildren(StructurePiece *startPiece, std::list<StructurePiece *> *pieces, Random *random)
{
    if(NetherBridgeRandomScope::active) {

	int zOff = 1;
	// compensate for weird negative-facing behaviour
	if (orientation == Direction::WEST || orientation == Direction::NORTH)
	{
		zOff = 5;
	}

	generateChildLeft((StartPiece *) startPiece, pieces, random, 0, zOff, netherBridgeNextInt(random,8) > 0);
	generateChildRight((StartPiece *) startPiece, pieces, random, 0, zOff, netherBridgeNextInt(random,8) > 0);

return;
    }

	int zOff = 1;
	if (orientation == Direction::WEST || orientation == Direction::NORTH) zOff = 5;
	generateChildLeft((StartPiece *)startPiece, pieces, random, 0, zOff, netherBridgeNextInt(random,8) > 0);
	generateChildRight((StartPiece *)startPiece, pieces, random, 0, zOff, netherBridgeNextInt(random,8) > 0);
}
NetherBridgePieces::CastleCorridorTBalconyPiece *NetherBridgePieces::CastleCorridorTBalconyPiece::createPiece(std::list<StructurePiece *> *pieces, Random *random, int footX, int footY, int footZ, int direction, int genDepth)
{
    if(NetherBridgeRandomScope::active) {

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -3, 0, 0, 9, 7, 9, direction);

	StartPiece *startPiece = NULL;	
	if(pieces != NULL) startPiece = ((NetherBridgePieces::StartPiece *) pieces->front());

    if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL)
	{
		delete box;
		return NULL;
	}

	return new CastleCorridorTBalconyPiece(genDepth, random, box, direction);

    }

	BoundingBox *box = BoundingBox::orientBox(footX, footY, footZ, -3, 0, 0, width, height, depth, direction);
	StartPiece *startPiece = NULL;
	if (pieces != NULL && !pieces->empty()) startPiece = ((NetherBridgePieces::StartPiece *)pieces->front());
	if (!isOkBox(box, startPiece) || StructurePiece::findCollisionPiece(pieces, box) != NULL) { delete box; return NULL; }
	return new CastleCorridorTBalconyPiece(genDepth, random, box, direction);
}
bool NetherBridgePieces::CastleCorridorTBalconyPiece::postProcess(Level *level, Random *random, BoundingBox *chunkBB)
{
    if(NetherBridgeRandomScope::active) {

	// floor
	generateBox(level, chunkBB, 0, 0, 0, 8, 1, 8, 112, 112, false);
	// room air
	generateBox(level, chunkBB, 0, 2, 0, 8, 5, 8, 0, 0, false);
	// corridor roof
	generateBox(level, chunkBB, 0, 6, 0, 8, 6, 5, 112, 112, false);

	// inside walls
	generateBox(level, chunkBB, 0, 2, 0, 2, 5, 0, 112, 112, false);
	generateBox(level, chunkBB, 6, 2, 0, 8, 5, 0, 112, 112, false);
	generateBox(level, chunkBB, 1, 3, 0, 1, 4, 0, 113, 113, false);
	generateBox(level, chunkBB, 7, 3, 0, 7, 4, 0, 113, 113, false);

	// balcony floor
	generateBox(level, chunkBB, 0, 2, 4, 8, 2, 8, 112, 112, false);
	generateBox(level, chunkBB, 1, 1, 4, 2, 2, 4, 0, 0, false);
	generateBox(level, chunkBB, 6, 1, 4, 7, 2, 4, 0, 0, false);

	// hand rails
	generateBox(level, chunkBB, 0, 3, 8, 8, 3, 8, 113, 113, false);
	generateBox(level, chunkBB, 0, 3, 6, 0, 3, 7, 113, 113, false);
	generateBox(level, chunkBB, 8, 3, 6, 8, 3, 7, 113, 113, false);

	// balcony walls
	generateBox(level, chunkBB, 0, 3, 4, 0, 5, 5, 112, 112, false);
	generateBox(level, chunkBB, 8, 3, 4, 8, 5, 5, 112, 112, false);
	generateBox(level, chunkBB, 1, 3, 5, 2, 5, 5, 112, 112, false);
	generateBox(level, chunkBB, 6, 3, 5, 7, 5, 5, 112, 112, false);
	generateBox(level, chunkBB, 1, 4, 5, 1, 5, 5, 113, 113, false);
	generateBox(level, chunkBB, 7, 4, 5, 7, 5, 5, 113, 113, false);

	// supports
	for (int z = 0; z <= 5; z++)
	{
		for (int x = 0; x <= 8; x++)
		{
			fillColumnDown(level, 112, 0, x, -1, z, chunkBB);
		}
	}

	return true;

    }

	generateBox(level, chunkBB, 0, 0, 0, 8, 1, 8, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 2, 0, 8, 5, 8, 0, 0, false);
	generateBox(level, chunkBB, 0, 6, 0, 8, 6, 5, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 0, 2, 0, 2, 5, 0, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 6, 2, 0, 8, 5, 0, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 1, 3, 0, 1, 4, 0, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 7, 3, 0, 7, 4, 0, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 0, 2, 4, 8, 2, 8, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 1, 1, 4, 2, 2, 4, 0, 0, false);
	generateBox(level, chunkBB, 6, 1, 4, 7, 2, 4, 0, 0, false);
	generateBox(level, chunkBB, 0, 3, 8, 8, 3, 8, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 0, 3, 6, 0, 3, 7, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 8, 3, 6, 8, 3, 7, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 0, 3, 4, 0, 5, 5, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 8, 3, 4, 8, 5, 5, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 1, 3, 5, 2, 5, 5, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 6, 3, 5, 7, 5, 5, Tile::netherBrick->id, Tile::netherBrick->id, false);
	generateBox(level, chunkBB, 1, 4, 5, 1, 5, 5, Tile::netherFence->id, Tile::netherFence->id, false);
	generateBox(level, chunkBB, 7, 4, 5, 7, 5, 5, Tile::netherFence->id, Tile::netherFence->id, false);
	for (int z = 0; z <= 5; z++)
		for (int x = 0; x <= 8; x++)
			fillColumnDown(level, Tile::netherBrick->id, 0, x, -1, z, chunkBB);
	return true;
}
