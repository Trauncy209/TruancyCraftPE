#pragma once
#include "NetherReferenceTerrain.h"
namespace ReferenceNether {
// Pinned no-game-rule-schematics profile. Scratch-world orchestration remains a
// finite TCPE adaptation, not a claim of full reference population equivalence.
static const float PopulationPI=3.141592654f;
template<class World> bool spring(World* level, Random* random, int x, int y, int z, int tile)
{
    if (level->getTile(x, y + 1, z) != 87) return false;
    if (level->getTile(x, y - 1, z) != 87) return false;

    if (level->getTile(x, y, z) != 0 && level->getTile(x, y, z) != 87) return false;

    int rockCount = 0;
    if (level->getTile(x - 1, y, z) == 87) rockCount++;
    if (level->getTile(x + 1, y, z) == 87) rockCount++;
    if (level->getTile(x, y, z - 1) == 87) rockCount++;
    if (level->getTile(x, y, z + 1) == 87) rockCount++;
	if (level->getTile(x, y - 1, z) == 87) rockCount++;

    int holeCount = 0;
    if (level->isEmptyTile(x - 1, y, z)) holeCount++;
    if (level->isEmptyTile(x + 1, y, z)) holeCount++;
    if (level->isEmptyTile(x, y, z - 1)) holeCount++;
    if (level->isEmptyTile(x, y, z + 1)) holeCount++;
	if (level->isEmptyTile(x, y - 1, z)) holeCount++;

    if (rockCount == 4 && holeCount == 1)
	{
        level->setTile(x, y, z, tile);
        // Reference immediate lava tick requires a live scheduler; see integration gaps.


    }

    return true;

}
template<class World> bool fire(World* level, Random* random, int x, int y, int z)
{
    for (int i = 0; i < 64; i++)
	{
        int x2 = x + random->nextInt(8) - random->nextInt(8);
        int y2 = y + random->nextInt(4) - random->nextInt(4);
        int z2 = z + random->nextInt(8) - random->nextInt(8);
        if (!level->isEmptyTile(x2, y2, z2)) continue;
        if (level->getTile(x2, y2 - 1, z2) != 87) continue;
        level->setTile(x2, y2, z2, 51);
    }

    return true;
}
template<class World> bool glow(World* level, Random* random, int x, int y, int z)
{
    if (!level->isEmptyTile(x, y, z)) return false;
    if (level->getTile(x, y + 1, z) != 87) return false;
    level->setTile(x, y, z, 89);

    for (int i = 0; i < 1500; i++)
	{
        int x2 = x + random->nextInt(8) - random->nextInt(8);
        int y2 = y - random->nextInt(12);
        int z2 = z + random->nextInt(8) - random->nextInt(8);
        if (level->getTile(x2, y2, z2) != 0) continue;

        int count = 0;
        for (int t = 0; t < 6; t++)
		{
            int tile = 0;
            if (t == 0) tile = level->getTile(x2 - 1, y2, z2);
            if (t == 1) tile = level->getTile(x2 + 1, y2, z2);
            if (t == 2) tile = level->getTile(x2, y2 - 1, z2);
            if (t == 3) tile = level->getTile(x2, y2 + 1, z2);
            if (t == 4) tile = level->getTile(x2, y2, z2 - 1);
            if (t == 5) tile = level->getTile(x2, y2, z2 + 1);

            if (tile == 89) count++;
        }

        if (count == 1) level->setTile(x2, y2, z2, 89);
    }

    return true;
}
template<class World> bool ore(World* level, Random* random, int x, int y, int z, int tile, int count, int targetTile)
{
    float dir = random->nextFloat() * PopulationPI;

    double x0 = x + 8 + Mth::sin(dir) * count / 8;
    double x1 = x + 8 - Mth::sin(dir) * count / 8;
    double z0 = z + 8 + Mth::cos(dir) * count / 8;
    double z1 = z + 8 - Mth::cos(dir) * count / 8;

    double y0 = y + random->nextInt(3) - 2;
    double y1 = y + random->nextInt(3) - 2;

	bool collisionsExpected = false;
	
    for (int d = 0; d <= count; d++)
	{
        double xx = x0 + (x1 - x0) * d / count;
        double yy = y0 + (y1 - y0) * d / count;
        double zz = z0 + (z1 - z0) * d / count;

        double ss = random->nextDouble() * count / 16;
        double r = (Mth::sin(d * PopulationPI / count) + 1) * ss + 1;
        double hr = (Mth::sin(d * PopulationPI / count) + 1) * ss + 1;

        int xt0 = Mth::floor(xx - r / 2);
        int yt0 = Mth::floor(yy - hr / 2);
        int zt0 = Mth::floor(zz - r / 2);
				  
        int xt1 = Mth::floor(xx + r / 2);
        int yt1 = Mth::floor(yy + hr / 2);
        int zt1 = Mth::floor(zz + r / 2);

		// A large % of ore placement is entirely into the air. Attempt to identify some of these early, by check the corners
		// of the area we are placing in to see if we are going to (very probably) be entirely above the height stored in the heightmap

		bool earlyReject = true;
		if     ( level->getHeightmap(xt0, zt0) >= yt0 ) earlyReject = false;
		else if( level->getHeightmap(xt1, zt0) >= yt0 ) earlyReject = false;
		else if( level->getHeightmap(xt0, zt1) >= yt0 ) earlyReject = false;
		else if( level->getHeightmap(xt1, zt1) >= yt0 ) earlyReject = false;

		if( earlyReject ) continue;

        for (int x2 = xt0; x2 <= xt1; x2++)
		{
            double xd = ((x2 + 0.5) - xx) / (r / 2);
            if (xd * xd < 1)
			{
                for (int y2 = yt0; y2 <= yt1; y2++)
				{
                    double yd = ((y2 + 0.5) - yy) / (hr / 2);
                    if (xd * xd + yd * yd < 1)
					{
                        for (int z2 = zt0; z2 <= zt1; z2++)
						{
                            double zd = ((z2 + 0.5) - zz) / (r / 2);
                            if (xd * xd + yd * yd + zd * zd < 1)
							{
                                if (level->getTile(x2, y2, z2) == targetTile)
								{
									level->setTileNoUpdate(x2, y2, z2, tile);		// 4J changed from setTileNoUpdate
								}
                            }
                        }
                    }
                }
            }
        }
    }


    return true;
}
template<class World> void mushroom(World* level,Random* random,int x,int y,int z,int tile) {
 for(int i=0;i<64;++i) {
  int x2=x+random->nextInt(8)-random->nextInt(8);
  int y2=y+random->nextInt(4)-random->nextInt(4);
  int z2=z+random->nextInt(8)-random->nextInt(8);
  if(level->isEmptyTile(x2,y2,z2) && level->canMushroomSurvive(x2,y2,z2)) level->setTileNoUpdate(x2,y2,z2,tile);
 }
}
inline void seedPopulation(Random& random,int64_t seed,int xt,int zt) {
 random.setSeed(seed);
 int64_t xs=random.nextLong()/2*2+1,zs=random.nextLong()/2*2+1;
 random.setSeed(int64_t((uint64_t(int64_t(xt))*uint64_t(xs)+uint64_t(int64_t(zt))*uint64_t(zs))^uint64_t(seed)));
}
template<class World> void populate(World* region,Random* random,int xo,int zo) {
 for(int i=0;i<8;++i) { int x=xo+random->nextInt(16)+8,y=random->nextInt(120)+4,z=zo+random->nextInt(16)+8; spring(region,random,x,y,z,10); }
 int count=random->nextInt(random->nextInt(10)+1)+1;
 for(int i=0;i<count;++i) {int x=xo+random->nextInt(16)+8,y=random->nextInt(120)+4,z=zo+random->nextInt(16)+8; fire(region,random,x,y,z);}
 count=random->nextInt(random->nextInt(10)+1);
 for(int i=0;i<count;++i) {int x=xo+random->nextInt(16)+8,y=random->nextInt(120)+4,z=zo+random->nextInt(16)+8; glow(region,random,x,y,z);}
 for(int i=0;i<10;++i) {int x=xo+random->nextInt(16)+8,y=random->nextInt(128),z=zo+random->nextInt(16)+8; glow(region,random,x,y,z);}
 for(int kind=0;kind<2;++kind) if(random->nextInt(1)==0) {int x=xo+random->nextInt(16)+8,y=random->nextInt(128),z=zo+random->nextInt(16)+8; mushroom(region,random,x,y,z,39+kind);}
 for(int i=0;i<16;++i) {int x=xo+random->nextInt(16),y=random->nextInt(108)+10,z=zo+random->nextInt(16); ore(region,random,x,y,z,153,13,87);}
}
}
