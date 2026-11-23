#ifndef NET_MINECRAFT_WORLD_LEVEL_DIMENSION__HellDimension_H__
#define NET_MINECRAFT_WORLD_LEVEL_DIMENSION__HellDimension_H__

//package net.minecraft.world.level.dimension;

#include "Dimension.h"
#include "../Level.h"
#include "../biome/BiomeSource.h"
#include "../biome/Biome.h"
#include "../../../util/Mth.h"

// FixedBiomeSource: a biome source that always returns one fixed biome.
// (Ported from 4jcraft Minecraft.World/FixedBiomeSource, adapted to the TCPE
//  BiomeSource surface — getBiome/getBiomeBlock/getTemperatureBlock.)
class FixedBiomeSource : public BiomeSource
{
public:
	Biome* fixed;
	float temperature;
	float downfall;

	Biome** biomesArr;

	FixedBiomeSource(Level* level, Biome* biome, float temp, float downfall)
		: BiomeSource(level), fixed(biome), temperature(temp), downfall(downfall), biomesArr(NULL)
	{
	}
	~FixedBiomeSource()
	{
		delete[] biomesArr;
	}

	virtual Biome* getBiome(int x, int z) { return fixed; }
	virtual Biome** getBiomeBlock(int x, int z, int w, int h)
	{
		int n = w * h;
		if (biomesArr == NULL || lenBiomes < n) {
			if (biomesArr) delete[] biomesArr;
			biomesArr = new Biome*[n];
			lenBiomes = n;
		}
		for (int i = 0; i < n; i++) biomesArr[i] = fixed;
		return biomesArr;
	}
	virtual float* getTemperatureBlock(int x, int z, int w, int h)
	{
		int n = w * h;
		if (temperatures == NULL || lenTemperatures < n) {
			if (temperatures) delete[] temperatures;
			temperatures = new float[n];
			lenTemperatures = n;
		}
		for (int i = 0; i < n; i++) temperatures[i] = temperature;
		return temperatures;
	}
};

class HellDimension : public Dimension
{
public:
	HellDimension()
	{
		id = -1;
	}

	virtual void init();
	virtual float* getSunriseColor(float td, float a) { return NULL; }
	virtual Vec3 getFogColor(float td, float a);
	virtual void updateLightRamp();
	virtual ChunkSource* createRandomLevelSource();
	virtual bool isNaturalDimension() { return false; }
	virtual bool isValidSpawn(int x, int z) { return false; }
	virtual float getTimeOfDay(long time, float a) { return 0.5f; }
	virtual bool mayRespawn() { return false; }
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_DIMENSION__HellDimension_H__*/
