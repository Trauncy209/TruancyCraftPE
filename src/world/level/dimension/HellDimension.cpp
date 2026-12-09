#include "HellDimension.h"
#include "../Level.h"
#include "../biome/BiomeSource.h"
#include "../biome/Biome.h"
#include "../chunk/ChunkSource.h"
#include "../tile/Tile.h"
#include "../levelgen/HellRandomLevelSource.h"
#include "../storage/LevelData.h"
#include "../levelgen/NetherGenerationPolicy.h"
#include "../../../util/Mth.h"
#include "../../entity/MobCategory.h"
#include "../../entity/EntityTypes.h"

void HellDimension::init()
{
	// Fixed nether biome (port of 4jcraft HellDimension::init).
	// Never inherit the default Overworld enemies from Biome's constructor.
	Biome::hell->getMobs(MobCategory::monster).clear();
	Biome::hell->getMobs(MobCategory::creature).clear();
	Biome::hell->getMobs(MobCategory::waterCreature).clear();
	Biome::MobList& enemies=Biome::hell->getMobs(MobCategory::monster);
	enemies.push_back(Biome::MobSpawnerData(MobTypes::Ghast,50,4,4));
	enemies.push_back(Biome::MobSpawnerData(MobTypes::PigZombie,100,4,4));
	// 0.5.26.1 audit fix: this per-level init() runs AFTER Biome::initBiomes()
	// and overwrites its mob list, so the encounterable Magma Cube weight (20)
	// must be set here too — otherwise it silently reverts to 1 and Magma
	// Cubes are effectively invisible in play. Keep in sync with Biome.cpp.
	enemies.push_back(Biome::MobSpawnerData(MobTypes::LavaSlime,20,4,4));
	biomeSource = new FixedBiomeSource(level, Biome::hell, 1.0f, 0.0f);
	ultraWarm = true;
	hasCeiling = true;
	id = -1;
}

Vec3 HellDimension::getFogColor(float /*td*/, float /*a*/)
{
	// Nether fog: dark red (port of 4jcraft eMinecraftColour_Nether_Fog_Colour).
	return Vec3(0.2f, 0.03f, 0.03f);
}

void HellDimension::updateLightRamp()
{
	float ambientLight = 0.10f;
	// The reference's Level::MAX_BRIGHTNESS is 15, not the 16-entry count.
	for (int i = 0; i <= 15; i++) {
		float v = (1 - i / 15.0f);
		brightnessRamp[i] = ((1 - v) / (v * 3 + 1)) * (1 - ambientLight) + ambientLight;
	}
}

ChunkSource* HellDimension::createRandomLevelSource()
{
	return new HellRandomLevelSource(level, level->getSeed(),netherGenerationPolicyFromSaved(level->getLevelData()->getNativeNetherGenerationVersion()));
}
