#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__NetherStalkTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__NetherStalkTile_H__

#include "Bush.h"
#include "../../item/Item.h"
#include "../../item/ItemInstance.h"

class NetherStalkTile : public Bush {
	static const int MAX_AGE = 3;
public:
	NetherStalkTile(int id, int tex) : Bush(id, tex) {
		float ss = 0.5f;
		setShape(0.5f - ss, 0, 0.5f - ss, 0.5f + ss, 0.25f, 0.5f + ss);
	}

	virtual void tick(Level* level, int x, int y, int z, Random* random) {
		int age = level->getData(x, y, z);
		if (age < MAX_AGE) {
			if (random->nextInt(10) == 0) {
				age++;
				level->setData(x, y, z, age);
			}
		}
		Bush::tick(level, x, y, z, random);
	}

	virtual bool mayPlaceOn(int tile) {
		return tile == Tile::hellSand->id;
	}

	virtual bool canSurvive(Level* level, int x, int y, int z) {
		return mayPlaceOn(level->getTile(x, y - 1, z));
	}

	virtual int getRenderShape() {
		return Tile::SHAPE_CROSS_TEXTURE;
	}

	// 4jcraft: growCropsToMax — set to fully grown
	virtual void growCropsToMax(Level* level, int x, int y, int z) {
		level->setData(x, y, z, MAX_AGE);
	}

	// 4jcraft: spawnResources — drops netherStalkSeeds on break
	virtual void spawnResources(Level* level, int x, int y, int z, int data, float odds, int playerBonus) {
		if (level->isClientSide) return;
		int count = 1;
		if (data >= MAX_AGE) {
			count = 2 + level->random.nextInt(3);
			if (playerBonus > 0) {
				count += level->random.nextInt(playerBonus + 1);
			}
		}
		for (int i = 0; i < count; i++) {
			popResource(level, x, y, z, ItemInstance(Item::netherStalkSeeds));
		}
	}

	// 4jcraft: cloneTileId — picks up as seeds item
	virtual int cloneTileId(Level* level, int x, int y, int z) {
		return Item::netherStalkSeeds->id;
	}
};

#endif
