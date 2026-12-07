#include "NetherBridgeFeature.h"
#include "NetherBridgePieces.h"
#include "../Level.h"
#include "../biome/Biome.h"
#include "../../entity/EntityTypes.h"
#include "../../../util/Random.h"
#include "../ChunkPos.h"
thread_local ReferenceNether::Random* NetherBridgeRandomScope::active = NULL;

NetherBridgeFeature::NetherBridgeFeature()
{
	isSpotSelected = false;
	generationPolicy = NetherGenerationPolicy::LegacyCandidate;
	netherFortressX = 0;
	netherFortressZ = 0;
	level = NULL;
	// 4jcraft bridgeEnemies: mobs that spawn inside the fortress
	bridgeEnemies.push_back(Biome::MobSpawnerData(MobTypes::Blaze, 10, 2, 3));
	bridgeEnemies.push_back(Biome::MobSpawnerData(MobTypes::PigZombie, 10, 4, 4));
	bridgeEnemies.push_back(Biome::MobSpawnerData(MobTypes::LavaSlime, 3, 4, 4));
	bridgeEnemies.push_back(Biome::MobSpawnerData(MobTypes::WitherSkeleton, 8, 4, 4));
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
		if(generationPolicy == NetherGenerationPolicy::ReferenceFiniteV1) {
			ReferenceNether::Random r(level->getSeed());
			r.nextInt();
			int chunk=r.nextInt(49);
			// Literal reference code selects [0,6], despite its [-3,3]
			// comment. Translate centered reference coordinates by +8 chunks.
			netherFortressX=8+chunk%7;
			netherFortressZ=8+chunk/7;
		} else {
			Random r(level->getSeed());
			r.nextInt();
			int chunk = r.nextInt(25);
			netherFortressX = 5 + chunk % 5;
			netherFortressZ = 5 + chunk / 5;
		}
		isSpotSelected = true;
	}
	return (x == netherFortressX && z == netherFortressZ);
}

void NetherBridgeFeature::apply(ChunkSource*,Level* l,int x,int z,unsigned char*,int) {
	level=l;
	if(level->getLevelData()->getGeneratorVersion()==LGV_INFINITE) {
		// Extend the native bounded-world selection into deterministic regions.
		// Region (0,0) retains the existing reference fortress's origin/seed.
		auto region=[](int c) {return c>=0?c/32:-((-c+31)/32);};
		for(int rx=region(x-8);rx<=region(x+8);++rx)
		for(int rz=region(z-8);rz<=region(z+8);++rz) {
			uint64_t seed=uint64_t(level->getSeed()) ^ uint64_t(int64_t(rx))*UINT64_C(341873128712) ^ uint64_t(int64_t(rz))*UINT64_C(132897987541);
			int fx,fz;
			if(generationPolicy==NetherGenerationPolicy::LegacyCandidate) {
				Random select((long)seed);select.nextInt();int pick=select.nextInt(25);
				fx=rx*32+5+pick%5;fz=rz*32+5+pick/5;
			} else {
				ReferenceNether::Random select(seed);select.nextInt();int pick=select.nextInt(49);
				fx=rx*32+8+pick%7;fz=rz*32+8+pick/7;
			}
			const auto key=std::make_pair(fx,fz);
			if(cachedStructures.find(key)!=cachedStructures.end())continue;
			if(generationPolicy==NetherGenerationPolicy::LegacyCandidate) {
				// Saved profile0 keeps its original selector, RNG and piece path.
				random.setSeed((long)seed);random.nextInt();NetherBridgeRandomScope scope(NULL);
				cachedStructures[key]=createStructureStart(fx,fz);continue;
			}
			ReferenceNether::Random rng(level->getSeed());
			int64_t xs=rng.nextLong(),zs=rng.nextLong();
			rng.setSeed(int64_t(uint64_t(int64_t(fx-8))*uint64_t(xs) ^ uint64_t(int64_t(fz-8))*uint64_t(zs) ^ uint64_t(level->getSeed())));
			rng.nextInt();NetherBridgeRandomScope scope(&rng);
			cachedStructures[key]=createStructureStart(fx,fz);
		}
		return;
	}
	if(x<0 || z<0 || x>=CHUNK_CACHE_WIDTH || z>=CHUNK_CACHE_WIDTH) return;
	isFeatureChunk(x,z,false); // select the single bounded-world origin
	if(generationPolicy == NetherGenerationPolicy::ReferenceFiniteV1) {
		const auto key=std::make_pair(netherFortressX,netherFortressZ);
		if(cachedStructures.find(key)!=cachedStructures.end()) return;
		ReferenceNether::Random rng(level->getSeed());
		int64_t xs=rng.nextLong(),zs=rng.nextLong();
		rng.setSeed(int64_t(uint64_t(int64_t(netherFortressX-8))*uint64_t(xs) ^
			uint64_t(int64_t(netherFortressZ-8))*uint64_t(zs) ^ uint64_t(level->getSeed())));
		rng.nextInt(); // StructureFeature::addFeature
		NetherBridgeRandomScope scope(&rng);
		cachedStructures[key]=createStructureStart(netherFortressX,netherFortressZ);
		return;
	}
	// Discover the fortress even if its origin lies outside LargeFeature's
	// search radius of the first explored chunk.
	random.setSeed(level->getSeed());
	addFeature(level,netherFortressX,netherFortressZ,x,z,NULL,0);
}

StructureStart *NetherBridgeFeature::createStructureStart(int x, int z)
{
	return new NetherBridgeStart(level, &random, x, z);
}

NetherBridgeFeature::NetherBridgeStart::NetherBridgeStart(Level *level, Random *random, int chunkX, int chunkZ)
{
	NetherBridgePieces::StartPiece *start = new NetherBridgePieces::StartPiece(random, chunkX*16 + 2, chunkZ*16 + 2, level);
	pieces.push_back(start);
	start->addChildren(start, &pieces, random);

	std::vector<StructurePiece *> *pendingChildren = &start->pendingChildren;
	while (!pendingChildren->empty())
	{
		int pos = netherBridgeNextInt(random,(int)pendingChildren->size());
		std::vector<StructurePiece *>::iterator it = pendingChildren->begin() + pos;
		StructurePiece *structurePiece = *it;
		pendingChildren->erase(it);
		structurePiece->addChildren(start, &pieces, random);
	}

	calculateBoundingBox();
	if(NetherBridgeRandomScope::active) {
		const int span=70-48+1-boundingBox->getYSpan();
		const int y0=span>1 ? 48+netherBridgeNextInt(random,span) : 48;
		const int dy=y0-boundingBox->y0;
		boundingBox->move(0,dy,0);
		for(StructurePiece* piece:pieces) piece->getBoundingBox()->move(0,dy,0);
		return;
	}
	int low=48;
	if(low+boundingBox->getYSpan()>=Level::DEPTH-5) low=Level::DEPTH-6-boundingBox->getYSpan();
	moveInsideHeights(level, random, low, 70);
}
