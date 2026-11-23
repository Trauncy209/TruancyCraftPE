#ifndef NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__LargeHellCaveFeature_H__
#define NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__LargeHellCaveFeature_H__

//package net.minecraft.world.level.levelgen;

#include "../../../util/Random.h"
#include "../../../util/Mth.h"

#include "LargeFeature.h"

#include "../Level.h"
#include "../storage/LevelData.h"
#include "../tile/Tile.h"

// Nether cave carver (port of 4jcraft Minecraft.World/LargeHellCaveFeature,
// adapted to the TCPE LargeFeature / unsigned-char blocks API). Carves air out
// of netherrack and fills low regions with lava, mirroring the overworld
// LargeCaveFeature pattern.
class LargeHellCaveFeature: public LargeFeature
{
protected:
	void addRoom(int xOffs, int zOffs, unsigned char* blocks, float xRoom, float yRoom, float zRoom) {
		float thickness=1+random.nextFloat()*6;
		long seed=random.nextLong();
		addTunnel(xOffs, zOffs, blocks, xRoom, yRoom, zRoom, thickness, 0, 0, -1, -1, 0.5, seed);
	}

	void addTunnel(int xOffs, int zOffs, unsigned char* blocks, float xCave, float yCave, float zCave, float thickness, float yRot, float xRot, int step, int dist, float yScale, long seed) {
		float xMid = (float)(xOffs * 16 + 8);
		float zMid = (float)(zOffs * 16 + 8);

		float yRota = 0;
		float xRota = 0;
		Random rnd(seed);

		if (dist <= 0) {
			int max = radius * 16 - 16;
			dist = max - rnd.nextInt(max / 4);
		}
		bool singleStep = false;

		if (step == -1) {
			step = dist / 2;
			singleStep = true;
		}

		int splitPoint = rnd.nextInt(dist / 2) + dist / 4;
		bool steep = rnd.nextInt(6) == 0;

		for (; step < dist; step++) {
			float rad = 1.5f + (sin(step * Mth::PI / dist) * thickness) * 1;
			float yRad = rad * yScale;

			float xc = cos(xRot);
			float xs = sin(xRot);
			xCave += cos(yRot) * xc;
			yCave += xs;
			zCave += sin(yRot) * xc;

			if (steep) xRot *= 0.92f; else xRot *= 0.7f;
			xRot += xRota * 0.1f;
			yRot += yRota * 0.1f;

			xRota *= 0.90f;
			yRota *= 0.75f;
			xRota += (rnd.nextFloat() - rnd.nextFloat()) * rnd.nextFloat() * 2;
			yRota += (rnd.nextFloat() - rnd.nextFloat()) * rnd.nextFloat() * 4;

			if (!singleStep && step == splitPoint && thickness > 1) {
				float left=rnd.nextFloat()*0.5f+0.5f;
				long leftSeed=rnd.nextLong();
				float right=rnd.nextFloat()*0.5f+0.5f;
				long rightSeed=rnd.nextLong();
				addTunnel(xOffs, zOffs, blocks, xCave, yCave, zCave, left, yRot-Mth::PI/2, xRot/3, step, dist, 1.0, leftSeed);
				addTunnel(xOffs, zOffs, blocks, xCave, yCave, zCave, right, yRot+Mth::PI/2, xRot/3, step, dist, 1.0, rightSeed);
				return;
			}
			if (!singleStep && rnd.nextInt(4) == 0) continue;

			{
				float xd = xCave - xMid;
				float zd = zCave - zMid;
				float remaining = (float)(dist - step);
				float rr = (thickness + 2) + 16;
				if (xd * xd + zd * zd - (remaining * remaining) > rr * rr) return;
			}

			if (xCave < xMid - 16 - rad * 2 || zCave < zMid - 16 - rad * 2 || xCave > xMid + 16 + rad * 2 || zCave > zMid + 16 + rad * 2) continue;

			int x0 = (int)floor(xCave - rad) - xOffs * 16 - 1;
			int x1 = (int)floor(xCave + rad) - xOffs * 16 + 1;
			int y0 = (int)floor(yCave - yRad) - 1;
			int y1 = (int)floor(yCave + yRad) + 1;
			int z0 = (int)floor(zCave - rad) - zOffs * 16 - 1;
			int z1 = (int)floor(zCave + rad) - zOffs * 16 + 1;

			if (x0 < 0) x0 = 0;
			if (x1 > 16) x1 = 16;
			if (y0 < 1) y0 = 1;
			if (y1 > Level::DEPTH - 8) y1 = Level::DEPTH - 8;
			if (z0 < 0) z0 = 0;
			if (z1 > 16) z1 = 16;

			// Skip carving into lava pools (port of the 4jcraft water/lava guard).
			bool detectedLava = false;
			for (int xx = x0; !detectedLava && xx < x1; xx++) {
				for (int zz = z0; !detectedLava && zz < z1; zz++) {
					for (int yy = y1 + 1; !detectedLava && yy >= y0 - 1; yy--) {
						int p = (xx * 16 + zz) * Level::DEPTH + yy;
						if (yy < 0 || yy >= Level::DEPTH) continue;
						if (blocks[p] == Tile::lava->id || blocks[p] == Tile::calmLava->id) detectedLava = true;
						if (yy != y0 - 1 && xx != x0 && xx != x1 - 1 && zz != z0 && zz != z1 - 1) yy = y0;
					}
				}
			}
			if (detectedLava) continue;

			for (int xx = x0; xx < x1; xx++) {
				float xd = ((xx + xOffs * 16 + 0.5f) - xCave) / rad;
				for (int zz = z0; zz < z1; zz++) {
					float zd = ((zz + zOffs * 16 + 0.5f) - zCave) / rad;
					int p = (xx * 16 + zz) * Level::DEPTH + y1 - 1;
					for (int yy = y1 - 1; yy >= y0; yy--) {
						float yd = (yy + 0.5f - yCave) / yRad;
						if (yd > -0.7 && xd * xd + yd * yd + zd * zd < 1) {
							int block = blocks[p];
							if (block == Tile::netherrack->id || block == Tile::dirt->id || block == Tile::grass->id) {
								blocks[p] = (unsigned char) 0;
							}
						}
						p--;
					}
				}
			}
			if (singleStep) break;
		}
	}

	void addFeature(Level* level, int x, int z, int xOffs, int zOffs, unsigned char* blocks, int blocksSize) {
		int caves = random.nextInt(random.nextInt(random.nextInt(10) + 1) + 1);
		if (random.nextInt(5) != 0) caves = 0;

		for (int cave = 0; cave < caves; cave++) {
			float xCave = (float)(x * 16 + random.nextInt(16));
			float yCave = (float)(random.nextInt(Level::DEPTH));
			float zCave = (float)(z * 16 + random.nextInt(16));

			int tunnels = 1;
			if (random.nextInt(4) == 0) {
				addRoom(xOffs, zOffs, blocks, xCave, yCave, zCave);
				tunnels += random.nextInt(4);
			}

			for (int i = 0; i < tunnels; i++) {
				float yRot = random.nextFloat() * Mth::PI * 2;
				float xRot = ((random.nextFloat() - 0.5f) * 2) / 8;
				float thickness = random.nextFloat() * 2 + random.nextFloat();
				long seed=random.nextLong();
				addTunnel(xOffs, zOffs, blocks, xCave, yCave, zCave, thickness * 2, yRot, xRot, 0, 0, 0.5, seed);
			}
		}
	}
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__LargeHellCaveFeature_H__*/
