#ifndef HELL_SPRING_FEATURE_H
#define HELL_SPRING_FEATURE_H

#include "feature/Feature.h"
#include "../tile/Tile.h"

class HellSpringFeature : public Feature {
private:
	int tile;
public:
	HellSpringFeature(int tile) : Feature() { this->tile = tile; }

	virtual bool place(Level* level, Random* random, int x, int y, int z) {
		return placeIn(level, random, x, y, z);
	}
	template<class World> bool placeIn(World* level, Random* random, int x, int y, int z) {
		if (level->getTile(x, y + 1, z) != Tile::netherrack->id) return false;
		if (level->getTile(x, y - 1, z) != Tile::netherrack->id) return false;
		if (level->getTile(x, y, z) != 0 && level->getTile(x, y, z) != Tile::netherrack->id) return false;

		int rockCount = 0;
		if (level->getTile(x - 1, y, z) == Tile::netherrack->id) rockCount++;
		if (level->getTile(x + 1, y, z) == Tile::netherrack->id) rockCount++;
		if (level->getTile(x, y, z - 1) == Tile::netherrack->id) rockCount++;
		if (level->getTile(x, y, z + 1) == Tile::netherrack->id) rockCount++;
		if (level->getTile(x, y - 1, z) == Tile::netherrack->id) rockCount++;

		int holeCount = 0;
		if (level->isEmptyTile(x - 1, y, z)) holeCount++;
		if (level->isEmptyTile(x + 1, y, z)) holeCount++;
		if (level->isEmptyTile(x, y, z - 1)) holeCount++;
		if (level->isEmptyTile(x, y, z + 1)) holeCount++;
		if (level->isEmptyTile(x, y - 1, z)) holeCount++;

		if (rockCount == 4 && holeCount == 1) {
			level->setTile(x, y, z, tile);
		}
		return true;
	}
};

#endif
