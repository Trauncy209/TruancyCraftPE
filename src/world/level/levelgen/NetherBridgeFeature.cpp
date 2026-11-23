#include "NetherBridgeFeature.h"
#include "NetherBridgePieces.h"
#include "../Level.h"
#include "../biome/Biome.h"
#include "../../entity/EntityTypes.h"
#include "../../../util/Random.h"

NetherBridgeFeature::NetherBridgeFeature()
{
	isSpotSelected = false;
	netherFortressX = 0;
	netherFortressZ = 0;
	level = NULL;
	// 4jcraft bridgeEnemies: mobs that spawn inside the fortress
	bridgeEnemies.push_back(Biome::MobSpawnerData(MobTypes::Blaze, 10, 2, 3));
	bridgeEnemies.push_back(Biome::MobSpawnerData(MobTypes::PigZombie, 10, 4, 4));
	bridgeEnemies.push_back(Biome::MobSpawnerData(MobTypes::LavaSlime, 3, 4, 4));
}

NetherBridgeFeature::~NetherBridgeFeature()
{
}

bool NetherBridgeFeature::isFeatureChunk(int x, int z, bool bIsSuperflat)
{
	// Force a single fortress in a fixed spot near the Nether origin so it is
	// always reachable. Mirrors 4jcraft's isSpotSelected logic (chunk in a 7x7
	// grid chosen from the level seed).
	if (!isSpotSelected)
	{
		Random r(level->getSeed());
		r.nextInt();
		int chunk = r.nextInt(49);
		netherFortressX = chunk % 7;
		netherFortressZ = chunk / 7;
		isSpotSelected = true;
	}
	return (x == netherFortressX && z == netherFortressZ);
}

StructureStart *NetherBridgeFeature::createStructureStart(int x, int z)
{
	return new NetherBridgeStart(level, &random, x, z);
}

NetherBridgeFeature::NetherBridgeStart::NetherBridgeStart(Level *level, Random *random, int chunkX, int chunkZ)
{
	NetherBridgePieces::StartPiece *start = new NetherBridgePieces::StartPiece(random, (chunkX << 4) + 2, (chunkZ << 4) + 2, level);
	pieces.push_back(start);
	start->addChildren(start, &pieces, random);

	std::vector<StructurePiece *> *pendingChildren = &start->pendingChildren;
	while (!pendingChildren->empty())
	{
		int pos = random->nextInt((int)pendingChildren->size());
		std::vector<StructurePiece *>::iterator it = pendingChildren->begin() + pos;
		StructurePiece *structurePiece = *it;
		pendingChildren->erase(it);
		structurePiece->addChildren(start, &pieces, random);
	}

	calculateBoundingBox();
	moveInsideHeights(level, random, 48, 70);
}
