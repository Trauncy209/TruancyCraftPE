#include "NetherReferenceTerrain.h"
namespace ReferenceNether {
using std::min;
static const float PI = 3.141592654f; // pinned Definitions.h, deliberately float

ImprovedNoise::ImprovedNoise()
{
	Random random;
	init(&random);
}

ImprovedNoise::ImprovedNoise(Random *random)
{
	init(random);
}

void ImprovedNoise::init(Random *random)
{
	p = new int[512];

    xo = random->nextDouble() * 256;
    yo = random->nextDouble() * 256;
    zo = random->nextDouble() * 256;
    for (int i = 0; i < 256; i++)
	{
        p[i] = i;
    }

    for (int i = 0; i < 256; i++)
	{
        int j = random->nextInt(256 - i) + i;
        int tmp = p[i];
        p[i] = p[j];
        p[j] = tmp;

        p[i + 256] = p[i];
    }
}

ImprovedNoise::~ImprovedNoise()
{
	delete [] p;
}

double ImprovedNoise::noise(double _x, double _y, double _z)
{
        double x = _x + xo;
        double y = _y + yo;
        double z = _z + zo;

        int xf = (int) x;
        int yf = (int) y;
        int zf = (int) z;

        if (x < xf) xf--;
        if (y < yf) yf--;
        if (z < zf) zf--;

        int X = xf & 255, // FIND UNIT CUBE THAT
        Y = yf & 255, // CONTAINS POINT.
        Z = zf & 255;

        x -= xf; // FIND RELATIVE X,Y,Z
        y -= yf; // OF POINT IN CUBE.
        z -= zf;

        double u = x * x * x * (x * (x * 6 - 15) + 10), // COMPUTE FADE CURVES
        v = y * y * y * (y * (y * 6 - 15) + 10), // FOR EACH OF X,Y,Z.
        w = z * z * z * (z * (z * 6 - 15) + 10);

        int A = p[X] + Y, AA = p[A] + Z, AB = p[A + 1] + Z, // HASH COORDINATES OF
        B = p[X + 1] + Y, BA = p[B] + Z, BB = p[B + 1] + Z; // THE 8 CUBE CORNERS,

        return lerp(w, lerp(v, lerp(u, grad(p[AA], x, y, z), // AND ADD
                grad(p[BA], x - 1, y, z)), // BLENDED
                lerp(u, grad(p[AB], x, y - 1, z), // RESULTS
                        grad(p[BB], x - 1, y - 1, z))),// FROM  8
                lerp(v, lerp(u, grad(p[AA + 1], x, y, z - 1), // CORNERS
                        grad(p[BA + 1], x - 1, y, z - 1)), // OF CUBE
                        lerp(u, grad(p[AB + 1], x, y - 1, z - 1), grad(p[BB + 1], x - 1, y - 1, z - 1))));

}

double ImprovedNoise::lerp(double t, double a, double b)
{
   return a + t * (b - a);
}

double ImprovedNoise::grad2(int hash, double x, double z)
{
    int h = hash & 15; // CONVERT LO 4 BITS OF HASH CODE
        
    double u = (1-((h&8)>>3))*x, // INTO 12 GRADIENT DIRECTIONS.
    v = h < 4 ? 0 : h == 12 || h == 14 ? x : z;
                
    return ((h & 1) == 0 ? u : -u) + ((h & 2) == 0 ? v : -v);
}

double ImprovedNoise::grad(int hash, double x, double y, double z)
{
    int h = hash & 15; // CONVERT LO 4 BITS OF HASH CODE
        
    double u = h < 8 ? x : y, // INTO 12 GRADIENT DIRECTIONS.
    v = h < 4 ? y : h == 12 || h == 14 ? x : z;
                
    return ((h & 1) == 0 ? u : -u) + ((h & 2) == 0 ? v : -v);
}

double ImprovedNoise::getValue(double x, double y)
{
	return noise(x, y, 0);
}

double ImprovedNoise::getValue(double x, double y, double z)
{
	return noise(x, y, z);
}

void ImprovedNoise::add(doubleArray buffer, double _x, double _y, double _z, int xSize, int ySize, int zSize, double xs, double ys, double zs, double pow)
{
    if (ySize==1)
	{
        int A = 0, AA = 0, B = 0, BA = 0;
        double vv0 = 0, vv2 = 0;
        int pp = 0;
        double scale = 1.0 / pow;
        for (int xx = 0; xx < xSize; xx++)
		{
            double x = _x + (xx) * xs + xo;
            int xf = (int) x;
            if (x < xf) xf--;
            int X = xf & 255;
            x -= xf;
            double u = x * x * x * (x * (x * 6 - 15) + 10);

            for (int zz = 0; zz < zSize; zz++)
			{
                double z = _z + (zz) * zs + zo;
                int zf = (int) z;
                if (z < zf) zf--;
                int Z = zf & 255;
                z -= zf;
                double w = z * z * z * (z * (z * 6 - 15) + 10);
                    
                A = p[X] + 0;
                AA = p[A] + Z;
                B = p[X + 1] + 0;
                BA = p[B] + Z;
                vv0 = lerp(u, grad2(p[AA], x, z), grad(p[BA], x - 1, 0, z));
                vv2 = lerp(u, grad(p[AA + 1], x, 0, z - 1), grad(p[BA + 1], x - 1, 0, z - 1));

                double val = lerp(w, vv0, vv2);

                buffer[pp++] += val * scale;
            }
        }
        return;
    }
    int pp = 0;
    double scale = 1 / pow;
    int yOld = -1;
    int A = 0, AA = 0, AB = 0, B = 0, BA = 0, BB = 0;
    double vv0 = 0, vv1 = 0, vv2 = 0, vv3 = 0;

    for (int xx = 0; xx < xSize; xx++)
	{
        double x = _x + (xx) * xs + xo;
        int xf = (int) x;
        if (x < xf) xf--;
        int X = xf & 255;
        x -= xf;
        double u = x * x * x * (x * (x * 6 - 15) + 10);


        for (int zz = 0; zz < zSize; zz++)
		{
            double z = _z + (zz) * zs + zo;
            int zf = (int) z;
            if (z < zf) zf--;
            int Z = zf & 255;
            z -= zf;
            double w = z * z * z * (z * (z * 6 - 15) + 10);


            for (int yy = 0; yy < ySize; yy++)
			{
                double y = _y + (yy) * ys + yo;
                int yf = (int) y;
                if (y < yf) yf--;
                int Y = yf & 255;
                y -= yf;
                double v = y * y * y * (y * (y * 6 - 15) + 10);

                if (yy == 0 || Y != yOld)
				{
                    yOld = Y;
                    A = p[X] + Y;
                    AA = p[A] + Z;
                    AB = p[A + 1] + Z;
                    B = p[X + 1] + Y;
                    BA = p[B] + Z;
                    BB = p[B + 1] + Z;
                    vv0 = lerp(u, grad(p[AA], x, y, z), grad(p[BA], x - 1, y, z));
                    vv1 = lerp(u, grad(p[AB], x, y - 1, z), grad(p[BB], x - 1, y - 1, z));
                    vv2 = lerp(u, grad(p[AA + 1], x, y, z - 1), grad(p[BA + 1], x - 1, y, z - 1));
                    vv3 = lerp(u, grad(p[AB + 1], x, y - 1, z - 1), grad(p[BB + 1], x - 1, y - 1, z - 1));
                }


                double v0 = lerp(v, vv0, vv1);
                double v1 = lerp(v, vv2, vv3);
                double val = lerp(w, v0, v1);

                buffer[pp++] += val * scale;
            }
        }
	}
}

PerlinNoise::PerlinNoise(int levels)
{
	Random random;
	init(&random, levels);
}

PerlinNoise::PerlinNoise(Random *random, int levels)
{
	init(random, levels);
}

void PerlinNoise::init(Random *random, int levels)
{
    this->levels = levels;
    noiseLevels = new ImprovedNoise *[levels];
    for (int i = 0; i < levels; i++)
	{
        noiseLevels[i] = new ImprovedNoise(random);
    }
}

PerlinNoise::~PerlinNoise()
{
	for( int i = 0; i < levels; i++ )
	{
		delete noiseLevels[i];
	}
	delete [] noiseLevels;
}

double PerlinNoise::getValue(double x, double y)
{
    double value = 0;
    double pow = 1;

    for (int i = 0; i < levels; i++)
	{
        value += noiseLevels[i]->getValue(x * pow, y * pow) / pow;
        pow /= 2;
    }

    return value;
}

double PerlinNoise::getValue(double x, double y, double z)
{
    double value = 0;
    double pow = 1;

    for (int i = 0; i < levels; i++)
	{
        value += noiseLevels[i]->getValue(x * pow, y * pow, z * pow) / pow;
        pow /= 2;
    }

    return value;
}

doubleArray PerlinNoise::getRegion(doubleArray buffer, int x, int y, int z, int xSize, int ySize, int zSize, double xScale, double yScale, double zScale)
{
    if (buffer.data == NULL) buffer = doubleArray(xSize * ySize * zSize);
    else for (unsigned int i = 0; i < buffer.length; i++)
        buffer[i] = 0;


    double pow = 1;

    for (int i = 0; i < levels; i++)
	{
        //            value += noiseLevels[i].getValue(x * pow, y * pow, z * pow) / pow;
        double xx = x * pow * xScale;
        double yy = y * pow * yScale;
        double zz = z * pow * zScale;
        int64_t xb = Mth::lfloor(xx);
        int64_t zb = Mth::lfloor(zz);
        xx -= xb;
        zz -= zb;
        xb %= 16777216;
        zb %= 16777216;
        xx += xb;
        zz += zb;
        noiseLevels[i]->add(buffer, xx, yy, zz, xSize, ySize, zSize, xScale * pow, yScale * pow, zScale * pow, pow);
        pow /= 2;
    }

    return buffer;
}

doubleArray PerlinNoise::getRegion(doubleArray sr, int x, int z, int xSize, int zSize, double xScale, double zScale, double pow)
{
	return getRegion(sr, x, 10, z, xSize, 1, zSize, xScale, 1, zScale);
}
void Terrain::prepareHeights(int xOffs, int zOffs, byteArray blocks)
{
    int xChunks = 16 / CHUNK_WIDTH;
    int waterHeight = 32;

    int xSize = xChunks + 1;
    int ySize = Level::genDepth / CHUNK_HEIGHT + 1;
    int zSize = xChunks + 1;
	doubleArray buffer;	// 4J - used to be declared with class level scope but tidying up for thread safety reasons
    buffer = getHeights(buffer, xOffs * xChunks, 0, zOffs * xChunks, xSize, ySize, zSize);

    for (int xc = 0; xc < xChunks; xc++)
	{
        for (int zc = 0; zc < xChunks; zc++)
		{
            for (int yc = 0; yc < Level::genDepth / CHUNK_HEIGHT; yc++)
			{
                double yStep = 1 / (double) CHUNK_HEIGHT;
                double s0 = buffer[((xc + 0) * zSize + (zc + 0)) * ySize + (yc + 0)];
                double s1 = buffer[((xc + 0) * zSize + (zc + 1)) * ySize + (yc + 0)];
                double s2 = buffer[((xc + 1) * zSize + (zc + 0)) * ySize + (yc + 0)];
                double s3 = buffer[((xc + 1) * zSize + (zc + 1)) * ySize + (yc + 0)];

                double s0a = (buffer[((xc + 0) * zSize + (zc + 0)) * ySize + (yc + 1)] - s0) * yStep;
                double s1a = (buffer[((xc + 0) * zSize + (zc + 1)) * ySize + (yc + 1)] - s1) * yStep;
                double s2a = (buffer[((xc + 1) * zSize + (zc + 0)) * ySize + (yc + 1)] - s2) * yStep;
                double s3a = (buffer[((xc + 1) * zSize + (zc + 1)) * ySize + (yc + 1)] - s3) * yStep;

                for (int y = 0; y < CHUNK_HEIGHT; y++)
				{
                    double xStep = 1 / (double) CHUNK_WIDTH;

                    double _s0 = s0;
                    double _s1 = s1;
                    double _s0a = (s2 - s0) * xStep;
                    double _s1a = (s3 - s1) * xStep;

                    for (int x = 0; x < CHUNK_WIDTH; x++)
					{
                        int offs = (x + xc * CHUNK_WIDTH) << Level::genDepthBitsPlusFour | (0 + zc * CHUNK_WIDTH) << Level::genDepthBits | (yc * CHUNK_HEIGHT + y);
                        int step = 1 << Level::genDepthBits;
                        double zStep = 1 / (double) CHUNK_WIDTH;

                        double val = _s0;
                        double vala = (_s1 - _s0) * zStep;
                        for (int z = 0; z < CHUNK_WIDTH; z++)
						{
                            int tileId = 0;
                            if (yc * CHUNK_HEIGHT + y < waterHeight)
							{
                                tileId = Tile::calmLava_Id;
                            }
                            if (val > 0)
							{
                                tileId = Tile::hellRock_Id;
                            }

                            blocks[offs] = (byte) tileId;
                            offs += step;
                            val += vala;
                        }
                        _s0 += _s0a;
                        _s1 += _s1a;
                    }

                    s0 += s0a;
                    s1 += s1a;
                    s2 += s2a;
                    s3 += s3a;
                }
            }
        }
    }
	delete [] buffer.data;
}
void Terrain::buildSurfaces(int xOffs, int zOffs, byteArray blocks)
{
    int waterHeight = Level::genDepth - 64;

    double s = 1 / 32.0;

    doubleArray sandBuffer(16*16);	// 4J - used to be declared with class level scope but moved here for thread safety
	doubleArray gravelBuffer(16*16);
	doubleArray depthBuffer(16*16);

    sandBuffer = perlinNoise2->getRegion(sandBuffer, xOffs * 16, zOffs * 16, 0, 16, 16, 1, s, s, 1);
    gravelBuffer = perlinNoise2->getRegion(gravelBuffer, xOffs * 16, 109, zOffs * 16, 16, 1, 16, s, 1, s);
    depthBuffer = perlinNoise3->getRegion(depthBuffer, xOffs * 16, zOffs * 16, 0, 16, 16, 1, s * 2, s * 2, s * 2);

    for (int x = 0; x < 16; x++)
	{
        for (int z = 0; z < 16; z++)
		{
            bool sand = (sandBuffer[x + z * 16] + random->nextDouble() * 0.2) > 0;
            bool gravel = (gravelBuffer[x + z * 16] + random->nextDouble() * 0.2) > 0;
            int runDepth = (int) (depthBuffer[x + z * 16] / 3 + 3 + random->nextDouble() * 0.25);

            int run = -1;

            byte top = (byte) Tile::hellRock_Id;
            byte material = (byte) Tile::hellRock_Id;

            for (int y = Level::genDepthMinusOne; y >= 0; y--)
			{
                int offs = (z * 16 + x) * Level::genDepth + y;

				// 4J Build walls around the level
				bool blockSet = false;
				if(!infinite && xOffs <= -(m_XZSize/2))
				{
					if( z - random->nextInt( 4 ) <= 0 || xOffs < -(m_XZSize/2) )
					{
						blocks[offs] = (byte) Tile::unbreakable_Id;
						blockSet = true;
					}
				}
				if(!infinite && zOffs <= -(m_XZSize/2))
				{
					if( x - random->nextInt( 4 ) <= 0 || zOffs < -(m_XZSize/2))
					{
						blocks[offs] = (byte) Tile::unbreakable_Id;
						blockSet = true;
					}
				}
				if(!infinite && xOffs >= (m_XZSize/2)-1)
				{
					if( z + random->nextInt(4) >= 15 || xOffs > (m_XZSize/2))
					{
						blocks[offs] = (byte) Tile::unbreakable_Id;
						blockSet = true;
					}
				}
				if(!infinite && zOffs >= (m_XZSize/2)-1)
				{
					if( x + random->nextInt(4) >= 15 || zOffs > (m_XZSize/2) )
					{
						blocks[offs] = (byte) Tile::unbreakable_Id;
						blockSet = true;
					}
				}
				if( blockSet ) continue;
				// End 4J Extra to build walls around the level

				if (y >= Level::genDepthMinusOne - random->nextInt(5) || y <= 0 + random->nextInt(5))
				{
                    blocks[offs] = (byte) Tile::unbreakable_Id;
                }
				else
				{
                    int old = blocks[offs];

                    if (old == 0)
					{
                        run = -1;
                    }
					else if (old == Tile::hellRock_Id)
					{
                        if (run == -1)
						{
                            if (runDepth <= 0)
							{
                                top = 0;
                                material = (byte) Tile::hellRock_Id;
                            }
							else if (y >= waterHeight - 4 && y <= waterHeight + 1)
							{
                                top = (byte) Tile::hellRock_Id;
                                material = (byte) Tile::hellRock_Id;
                                if (gravel) top = (byte) Tile::gravel_Id;
                                if (gravel) material = (byte) Tile::hellRock_Id;
								if (sand)
								{
									// 4J Stu - Make some nether wart spawn outside of the nether fortresses
									if(random->nextInt(16) == 0)
									{
										top = (byte) Tile::netherStalk_Id;
										
										// Place the nether wart on top of the soul sand
										y += 1;
										int genDepthMinusOne = Level::genDepthMinusOne; // Take into local int for PS4 as min takes a reference to the const int there and then needs the value to exist for the linker
										y = min(y, genDepthMinusOne);
										runDepth += 1;
										offs = (z * 16 + x) * Level::genDepth + y;
									}
									else
									{
										top = (byte) Tile::hellSand_Id;
									}
								}
                                if (sand) material = (byte) Tile::hellSand_Id;
                            }

                            if (y < waterHeight && top == 0) top = (byte) Tile::calmLava_Id;

                            run = runDepth;
							// 4J Stu - If sand, then allow adding nether wart at heights below the water level
                            if (y >= waterHeight - 1 || sand) blocks[offs] = top;
                            else blocks[offs] = material;
                        }
						else if (run > 0)
						{
                            run--;
                            blocks[offs] = material;
                        }
                    }
                }
            }
        }
    }
    delete [] sandBuffer.data;
	delete [] gravelBuffer.data;
	delete [] depthBuffer.data;
}
doubleArray Terrain::getHeights(doubleArray buffer, int x, int y, int z, int xSize, int ySize, int zSize)
{
    if (buffer.data == NULL)
	{
        buffer = doubleArray(xSize * ySize * zSize);
    }

    double s = 1 * 684.412;
    double hs = 1 * 684.412 * 3;

	doubleArray pnr, ar, br, sr, dr, fi, fis;	// 4J - used to be declared with class level scope but moved here for thread safety

    sr = scaleNoise->getRegion(sr, x, y, z, xSize, 1, zSize, 1.0, 0, 1.0);
    dr = depthNoise->getRegion(dr, x, y, z, xSize, 1, zSize, 100.0, 0, 100.0);

    pnr = perlinNoise1->getRegion(pnr, x, y, z, xSize, ySize, zSize, s / 80.0, hs / 60.0, s / 80.0);
    ar = lperlinNoise1->getRegion(ar, x, y, z, xSize, ySize, zSize, s, hs, s);
    br = lperlinNoise2->getRegion(br, x, y, z, xSize, ySize, zSize, s, hs, s);

    int p = 0;
    int pp = 0;
    doubleArray yoffs = doubleArray(ySize);
    for (int yy = 0; yy < ySize; yy++)
	{
        yoffs[yy] = cos(yy * PI * 6 / (double) ySize) * 2;

        double dd = yy;
        if (yy > ySize / 2)
		{
            dd = (ySize - 1) - yy;
        }
        if (dd < 4) {
            dd = 4 - dd;
            yoffs[yy] -= dd * dd * dd * 10;
        }
    }

    for (int xx = 0; xx < xSize; xx++)
	{
        for (int zz = 0; zz < zSize; zz++)
		{
            double scale = ((sr[pp] + 256.0) / 512);
            if (scale > 1) scale = 1;

            double floating = 0;

            double depth = (dr[pp] / 8000.0);
            if (depth < 0) depth = -depth;
            depth = depth * 3.0 - 3.0;

            if (depth < 0)
			{
                depth = depth / 2;
                if (depth < -1) depth = -1;
                depth = depth / 1.4;
                depth /= 2;
                scale = 0;
            }
			else
			{
                if (depth > 1) depth = 1;
                depth = depth / 6;
            }
            scale = (scale) + 0.5;
            depth = depth * ySize / 16;
            pp++;

            for (int yy = 0; yy < ySize; yy++)
			{
                double val = 0;

                double yOffs = yoffs[yy];

                double bb = ar[p] / 512;
                double cc = br[p] / 512;

                double v = (pnr[p] / 10 + 1) / 2;
                if (v < 0) val = bb;
                else if (v > 1) val = cc;
                else val = bb + (cc - bb) * v;
                val -= yOffs;

                if (yy > ySize - 4)
				{
                    double slide = (yy - (ySize - 4)) / (4 - 1.0f);
                    val = val * (1 - slide) + -10 * slide;
                }

                if (yy < floating)
				{
                    double slide = (floating - yy) / (4);
                    if (slide < 0) slide = 0;
                    if (slide > 1) slide = 1;
                    val = val * (1 - slide) + -10 * slide;
                }

                buffer[p] = val;
                p++;
            }
        }
    }

	delete [] pnr.data;
	delete [] ar.data;
	delete [] br.data;
	delete [] sr.data;
	delete [] dr.data;
	delete [] fi.data;
	delete [] fis.data;
	delete [] yoffs.data;

    return buffer;
}

namespace {
struct SinTable {
 float values[65536];
 SinTable() { for(int i=0;i<65536;++i) values[i]=float(::sin(i*PI*2/65536.0f)); }
};
const SinTable& sineTable() { static const SinTable table; return table; }
}
float Mth::sin(float x) { return sineTable().values[int(x*(65536.0f/(PI*2)))&65535]; }
float Mth::cos(float x) { return sineTable().values[int(x*(65536.0f/(PI*2))+65536/4)&65535]; }
void Caves::apply(int64_t seed,int x,int z,byteArray blocks) {
 random->setSeed(seed);
 int64_t xs=random->nextLong(),zs=random->nextLong();
 for(int cx=x-radius;cx<=x+radius;++cx) for(int cz=z-radius;cz<=z+radius;++cz) {
  random->setSeed(int64_t((uint64_t(int64_t(cx))*uint64_t(xs)) ^ (uint64_t(int64_t(cz))*uint64_t(zs)) ^ uint64_t(seed)));
  addFeature(0,cx,cz,x,z,blocks);
 }
}

void Caves::addRoom(int xOffs, int zOffs, byteArray blocks, double xRoom, double yRoom, double zRoom)
{
        addTunnel(xOffs, zOffs, blocks, xRoom, yRoom, zRoom, 1 + random->nextFloat() * 6, 0, 0, -1, -1, 0.5);
}

void Caves::addTunnel(int xOffs, int zOffs, byteArray blocks, double xCave, double yCave, double zCave, float thickness, float yRot, float xRot, int step, int dist, double yScale)
{
    double xMid = xOffs * 16 + 8;
    double zMid = zOffs * 16 + 8;

    float yRota = 0;
    float xRota = 0;
    Random *random = new Random(this->random->nextLong());

    if (dist <= 0)
	{
        int max = radius * 16 - 16;
        dist = max - random->nextInt(max / 4);
    }
    bool singleStep = false;

    if (step == -1)
	{
        step = dist / 2;
        singleStep = true;
    }


    int splitPoint = random->nextInt(dist / 2) + dist / 4;
    bool steep = random->nextInt(6) == 0;

    for (; step < dist; step++)
	{
        double rad = 1.5 + (Mth::sin(step * PI / dist) * thickness) * 1;
        double yRad = rad * yScale;

        float xc = Mth::cos(xRot);
        float xs = Mth::sin(xRot);
        xCave += Mth::cos(yRot) * xc;
        yCave += xs;
        zCave += Mth::sin(yRot) * xc;

        if (steep)
		{
            xRot *= 0.92f;
        }
		else
		{
            xRot *= 0.7f;
        }
        xRot += xRota * 0.1f;
        yRot += yRota * 0.1f;

        xRota *= 0.90f;
        yRota *= 0.75f;
        xRota += (random->nextFloat() - random->nextFloat()) * random->nextFloat() * 2;
        yRota += (random->nextFloat() - random->nextFloat()) * random->nextFloat() * 4;


        if (!singleStep && step == splitPoint && thickness > 1)
		{
            addTunnel(xOffs, zOffs, blocks, xCave, yCave, zCave, random->nextFloat() * 0.5f + 0.5f, yRot - PI / 2, xRot / 3, step, dist, 1.0);
            addTunnel(xOffs, zOffs, blocks, xCave, yCave, zCave, random->nextFloat() * 0.5f + 0.5f, yRot + PI / 2, xRot / 3, step, dist, 1.0);
			delete random;
            return;
        }
        if (!singleStep && random->nextInt(4) == 0) continue;

        {
            double xd = xCave - xMid;
            double zd = zCave - zMid;
            double remaining = dist - step;
            double rr = (thickness + 2) + 16;
            if (xd * xd + zd * zd - (remaining * remaining) > rr * rr)
			{
				delete random;
                return;
            }
        }

        if (xCave < xMid - 16 - rad * 2 || zCave < zMid - 16 - rad * 2 || xCave > xMid + 16 + rad * 2 || zCave > zMid + 16 + rad * 2) continue;

        int x0 = Mth::floor(xCave - rad) - xOffs * 16 - 1;
        int x1 = Mth::floor(xCave + rad) - xOffs * 16 + 1;

        int y0 = Mth::floor(yCave - yRad) - 1;
        int y1 = Mth::floor(yCave + yRad) + 1;

        int z0 = Mth::floor(zCave - rad) - zOffs * 16 - 1;
        int z1 = Mth::floor(zCave + rad) - zOffs * 16 + 1;

        if (x0 < 0) x0 = 0;
        if (x1 > 16) x1 = 16;

        if (y0 < 1) y0 = 1;
        if (y1 > Level::genDepth - 8) y1 = Level::genDepth - 8;

        if (z0 < 0) z0 = 0;
        if (z1 > 16) z1 = 16;

        bool detectedWater = false;
        for (int xx = x0; !detectedWater && xx < x1; xx++)
		{
            for (int zz = z0; !detectedWater && zz < z1; zz++)
			{
                for (int yy = y1 + 1; !detectedWater && yy >= y0 - 1; yy--)
				{
                    int p = (xx * 16 + zz) * Level::genDepth + yy;
                    if (yy < 0 || yy >= Level::genDepth) continue;
                    if (blocks[p] == Tile::lava_Id || blocks[p] == Tile::calmLava_Id)
					{
                        detectedWater = true;
                    }
                    if (yy != y0 - 1 && xx != x0 && xx != x1 - 1 && zz != z0 && zz != z1 - 1)
					{
                        yy = y0;
                    }
                }
            }
        }
        if (detectedWater) continue;

        for (int xx = x0; xx < x1; xx++)
		{
            double xd = ((xx + xOffs * 16 + 0.5) - xCave) / rad;
            for (int zz = z0; zz < z1; zz++)
			{
                double zd = ((zz + zOffs * 16 + 0.5) - zCave) / rad;
                int p = (xx * 16 + zz) * Level::genDepth + y1;
                for (int yy = y1 - 1; yy >= y0; yy--)
				{
                    double yd = (yy + 0.5 - yCave) / yRad;
                    if (yd > -0.7 && xd * xd + yd * yd + zd * zd < 1)
					{
                        int block = blocks[p];
                        if (block == Tile::hellRock_Id || block == Tile::dirt_Id || block == Tile::grass_Id)
						{
                            blocks[p] = (byte) 0;
                        }
                    }
                    p--;
                }
            }
        }
        if (singleStep) break;
    }
	delete random;
}


void Caves::addFeature(Level *level, int x, int z, int xOffs, int zOffs, byteArray blocks)
{
    int caves = random->nextInt(random->nextInt(random->nextInt(10) + 1) + 1);
    if (random->nextInt(5) != 0) caves = 0;

    for (int cave = 0; cave < caves; cave++)
	{
        double xCave = x * 16 + random->nextInt(16);
        double yCave = random->nextInt(Level::genDepth);
        double zCave = z * 16 + random->nextInt(16);

        int tunnels = 1;
        if (random->nextInt(4) == 0) {
            addRoom(xOffs, zOffs, blocks, xCave, yCave, zCave);
            tunnels += random->nextInt(4);
        }

        for (int i = 0; i < tunnels; i++) {

            float yRot = random->nextFloat() * PI * 2;
            float xRot = ((random->nextFloat() - 0.5f) * 2) / 8;
            float thickness = random->nextFloat() * 2 + random->nextFloat();

            addTunnel(xOffs, zOffs, blocks, xCave, yCave, zCave, thickness*2, yRot, xRot, 0, 0, 0.5);
        }
    }
}


}
