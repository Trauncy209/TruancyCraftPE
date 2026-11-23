#include "HellDimension.h"
#include "../Level.h"
#include "../biome/BiomeSource.h"
#include "../biome/Biome.h"
#include "../chunk/ChunkSource.h"
#include "../tile/Tile.h"
#include "../levelgen/HellRandomLevelSource.h"
#include "../../../util/Mth.h"

void HellDimension::init()
{
	// Fixed nether biome (port of 4jcraft HellDimension::init).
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
	for (int i = 0; i <= 15; /*Level::MAX_BRIGHTNESS;*/ i++) {
		float v = (1 - i / (float) (16 /*Level::MAX_BRIGHTNESS*/));
		brightnessRamp[i] = ((1 - v) / (v * 3 + 1)) * (1 - ambientLight) + ambientLight;
	}
}

ChunkSource* HellDimension::createRandomLevelSource()
{
	return new HellRandomLevelSource(level, level->getSeed());
}
