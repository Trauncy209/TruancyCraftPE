#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__FireTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__FireTile_H__

//package net.minecraft.world.level.tile;

#include "../../../util/Random.h"
#include "../material/Material.h"
#include "../Level.h"
#include "../WeatherEcology.h"
#include "../dimension/FireSpread.h"

#include "Tile.h"
#include "PortalTile.h"

class FireTile: public Tile
{
    int flameOdds[256];
    int burnOdds[256];
public:
    static const int FLAME_INSTANT = 60;
    static const int FLAME_EASY = 30;
    static const int FLAME_MEDIUM = 15;
    static const int FLAME_HARD = 5;

    static const int BURN_INSTANT = 100;
    static const int BURN_EASY = 60;
    static const int BURN_MEDIUM = 20;
    static const int BURN_HARD = 5;
    static const int BURN_NEVER = 0;

	FireTile(int id, int tex)
	:	Tile(id, tex, Material::fire)
	{
		for (int i = 0; i < 256; ++i)
			flameOdds[i] = burnOdds[i] = 0;

        setFlammable(Tile::wood->id, FLAME_HARD, BURN_MEDIUM);
        setFlammable(Tile::treeTrunk->id, FLAME_HARD, BURN_HARD);
        setFlammable(((Tile*)Tile::leaves)->id, FLAME_EASY, BURN_EASY);
        setFlammable(Tile::bookshelf->id, FLAME_EASY, BURN_MEDIUM);
        setFlammable(Tile::tnt->id, FLAME_MEDIUM, BURN_INSTANT);
        setFlammable(Tile::cloth->id, FLAME_EASY, BURN_EASY);
        setFlammable(Tile::fence->id, FLAME_HARD, BURN_MEDIUM);
        setFlammable(Tile::stairs_wood->id, FLAME_HARD, BURN_MEDIUM);
        setFlammable(Tile::tallgrass->id, FLAME_INSTANT, BURN_INSTANT);

        // Simulation already schedules its own ticks in onPlace. Do not also
        // random-tick fire; ambient particles/sounds run independently below.
    }

    AABB* getAABB(Level* level, int x, int y, int z) {
        return NULL;
    }

    bool blocksLight() {
        return false;
    }

    bool isSolidRender() {
        return false;
    }

    int getRenderLayer() override {
        return Tile::RENDERLAYER_ALPHATEST;
    }

    bool isCubeShaped() {
        return false;
    }

    int getRenderShape() {
        return Tile::SHAPE_FIRE;
    }

    int getResourceCount(Random* random) {
        return 0;
    }

    int getTickDelay() {
        return 10;
    }

    void tick(Level* level, int x, int y, int z, Random* random) {
        const bool infiniBurn = !level->isJavaServerLevel() && Tile::netherrack &&
            level->getTile(x, y - 1, z) == Tile::netherrack->id;

        // Scheduled fire ticks remain active even when random ticking is off.
        // Native authoritative rain reaches the fire through its own column or
        // an exposed horizontal neighbor; retain existing non-weather behavior.
        if (!infiniBurn && !level->isClientSide && !level->isJavaServerLevel() &&
            (WeatherEcology::exposedToRain(*level, x, y, z) ||
             WeatherEcology::exposedToRain(*level, x - 1, y, z) ||
             WeatherEcology::exposedToRain(*level, x + 1, y, z) ||
             WeatherEcology::exposedToRain(*level, x, y, z - 1) ||
             WeatherEcology::exposedToRain(*level, x, y, z + 1))) {
            level->setTile(x, y, z, 0);
            return;
        }

        int age = level->getData(x, y, z);
        if (age < 15) {
            level->setData(x, y, z, age + 1);
        }
        // Continue checking aged fire, including weather/support changes.
        level->addToTickNextTick(x, y, z, id, getTickDelay());
        if (!infiniBurn && !isValidFireLocation(level, x, y, z)) {
            if (!level->isSolidBlockingTile(x, y - 1, z) || age > 3) level->setTile(x, y, z, 0);
            return;
        }

        if (!infiniBurn && !canBurn(level, x, y - 1, z)) {
            if (age == 15 && random->nextInt(4) == 0) {
                level->setTile(x, y, z, 0);
                return;
            }
        }

        // 4jcraft parity: checkBurnOut (age-gated ignition) on all 6 neighbors.
        checkBurnOut(level, x + 1, y, z, 300, random, age);
        checkBurnOut(level, x - 1, y, z, 300, random, age);
        checkBurnOut(level, x, y - 1, z, 250, random, age);
        checkBurnOut(level, x, y + 1, z, 250, random, age);
        checkBurnOut(level, x, y, z - 1, 300, random, age);
        checkBurnOut(level, x, y, z + 1, 300, random, age);

        // 4jcraft parity: neighborhood spread gated by the FireSpreads toggle.
        if (FireSpread::enabled()) {
            for (int xx = x - 1; xx <= x + 1; xx++) {
                for (int zz = z - 1; zz <= z + 1; zz++) {
                    for (int yy = y - 1; yy <= y + 4; yy++) {
                        if (xx == x && yy == y && zz == z) continue;

                        int rate = 100;
                        if (yy > y + 1) {
                            rate += ((yy - (y + 1)) * 100);
                        }

                        int fodds = getFireOdds(level, xx, yy, zz);
                        if (fodds > 0) {
                            // 4jcraft age-based odds: older fire spreads slower.
                            int odds = (fodds + 40) / (age + 30);
                            if (odds > 0 && random->nextInt(rate) <= odds) {
                                // Don't spread into rain-exposed cells.
                                if (!WeatherEcology::exposedToRain(*level, xx, yy, zz)) {
                                    int tAge = age + random->nextInt(5) / 4;
                                    if (tAge > 15) tAge = 15;
                                    level->setTileAndData(xx, yy, zz, this->id, tAge);
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    bool mayPick() {
        return false;
    }

    bool canBurn(LevelSource* level, int x, int y, int z) {
        int tile = level->getTile(x, y, z) & 0xff;
        return tile > 0 && tile < Tile::NUM_BLOCK_TYPES && flameOdds[tile] > 0;
    }

    int getFlammability(Level* level, int x, int y, int z, int odds) {

        int tile = level->getTile(x, y, z) & 0xff;
        int f = (tile > 0 && tile < Tile::NUM_BLOCK_TYPES) ? flameOdds[tile] : 0;
        if (f > odds) return f;
        return odds;
    }


    bool mayPlace(Level* level, int x, int y, int z, unsigned char face) {
        return level->isSolidBlockingTile(x, y - 1, z) || isValidFireLocation(level, x, y, z);
    }

    void neighborChanged(Level* level, int x, int y, int z, int type) {
        if (!level->isSolidBlockingTile(x, y - 1, z) && !isValidFireLocation(level, x, y, z)) {
            level->setTile(x, y, z, 0);
            return;
        }
    }

    void onPlace(Level* level, int x, int y, int z) {
        // Portal creation replaces this very cell. Never clear it afterwards.
        if (!level->isClientSide && !level->isJavaServerLevel() &&
            PortalTile::trySpawnPortal(level, x, y, z, true)) return;
        if (!level->isSolidBlockingTile(x, y - 1, z) && !isValidFireLocation(level, x, y, z)) {
            level->setTile(x, y, z, 0);
            return;
        }
        level->addToTickNextTick(x, y, z, id, getTickDelay());
    }

    bool isFlammable(int tile) {
        return flameOdds[tile] > 0;
    }

    void ignite(Level* level, int x, int y, int z) {
        bool lit = false;
        if (!lit) lit = tryIgnite(level, x, y + 1, z);
        if (!lit) lit = tryIgnite(level, x - 1, y, z);
        if (!lit) lit = tryIgnite(level, x + 1, y, z);
        if (!lit) lit = tryIgnite(level, x, y, z - 1);
        if (!lit) lit = tryIgnite(level, x, y, z + 1);
        if (!lit) lit = tryIgnite(level, x, y - 1, z);
        if (!lit) {
            level->setTile(x, y, z, Tile::fire->id);
        }
    }

    void animateTick(Level* level, int x, int y, int z, Random* random) {
        if(!level || !random || level->isJavaServerLevel() || !level->hasChunkAtNow(x,y,z))return;
        // Ambient effects must not create terrain at a streamed chunk seam.
        // Finite-world borders are immutable empty space, not missing chunks.
        const int dx[4]={-1,1,0,0},dz[4]={0,0,-1,1};
        for(int side=0;side<4;++side) {
            const int nx=x+dx[side],nz=z+dz[side];
            if(level->getLevelData()->getGeneratorVersion()!=LGV_INFINITE && !level->inRange(nx,y,nz))continue;
            if(!level->hasChunkAtNow(nx,y,nz))return;
        }
        if(level->getTile(x,y,z)!=id)return;
        if(random->nextInt(24)==0)
            level->playSound(x+.5f,y+.5f,z+.5f,"fire.fire",1.f+random->nextFloat(),random->nextFloat()*.7f+.3f);

        if (level->isSolidBlockingTile(x, y - 1, z) || Tile::fire->canBurn(level, x, y - 1, z)) {
            for (int i = 0; i < 3; i++) {
                float xx = x + random->nextFloat();
                float yy = y + random->nextFloat() * 0.5f + 0.5f;
                float zz = z + random->nextFloat();
                level->addParticle(PARTICLETYPE(largesmoke), xx, yy, zz, 0, 0, 0);
            }
        } else {
            if (Tile::fire->canBurn(level, x - 1, y, z)) {
                for (int i = 0; i < 2; i++) {
                    float xx = x + random->nextFloat() * 0.1f;
                    float yy = y + random->nextFloat();
                    float zz = z + random->nextFloat();
                    level->addParticle(PARTICLETYPE(largesmoke), xx, yy, zz, 0, 0, 0);
                }
            }
            if (Tile::fire->canBurn(level, x + 1, y, z)) {
                for (int i = 0; i < 2; i++) {
                    float xx = x + 1 - random->nextFloat() * 0.1f;
                    float yy = y + random->nextFloat();
                    float zz = z + random->nextFloat();
                    level->addParticle(PARTICLETYPE(largesmoke), xx, yy, zz, 0, 0, 0);
                }
            }
            if (Tile::fire->canBurn(level, x, y, z - 1)) {
                for (int i = 0; i < 2; i++) {
                    float xx = x + random->nextFloat();
                    float yy = y + random->nextFloat();
                    float zz = z + random->nextFloat() * 0.1f;
                    level->addParticle(PARTICLETYPE(largesmoke), xx, yy, zz, 0, 0, 0);
                }
            }
            if (Tile::fire->canBurn(level, x, y, z + 1)) {
                for (int i = 0; i < 2; i++) {
                    float xx = x + random->nextFloat();
                    float yy = y + random->nextFloat();
                    float zz = z + 1 - random->nextFloat() * 0.1f;
                    level->addParticle(PARTICLETYPE(largesmoke), xx, yy, zz, 0, 0, 0);
                }
            }
            if (Tile::fire->canBurn(level, x, y + 1, z)) {
                for (int i = 0; i < 2; i++) {
                    float xx = x + random->nextFloat();
                    float yy = y + 1 - random->nextFloat() * 0.1f;
                    float zz = z + random->nextFloat();
                    level->addParticle(PARTICLETYPE(largesmoke), xx, yy, zz, 0, 0, 0);
                }
            }
        }
    }

private:
    void setFlammable(int id, int flame, int burn) {
        flameOdds[id] = flame;
        burnOdds[id] = burn;
    }

    // 4jcraft parity: age-gated ignition. Burning blocks have a 5/(age+10)
    // chance to catch fire (vs. being consumed) when FireSpreads is enabled.
    void checkBurnOut(Level* level, int x, int y, int z, int chance, Random* random, int age) {
        int tile = level->getTile(x, y, z) & 0xff;
        if (tile <= 0 || tile >= Tile::NUM_BLOCK_TYPES) return;
        int odds = burnOdds[tile];
        if (random->nextInt(chance) < odds) {
            bool wasTnt = tile == Tile::tnt->id;
            if (random->nextInt(age + 10) < 5 && !WeatherEcology::exposedToRain(*level, x, y, z) && FireSpread::enabled()) {
                int tAge = age + random->nextInt(5) / 4;
                if (tAge > 15) tAge = 15;
                level->setTileAndData(x, y, z, this->id, tAge);
            } else {
                level->setTile(x, y, z, 0);
            }
            if (wasTnt) {
                Tile::tnt->destroy(level, x, y, z, 0);
            }
        }
    }

    bool isValidFireLocation(Level* level, int x, int y, int z) {
        if (canBurn(level, x + 1, y, z)) return true;
        if (canBurn(level, x - 1, y, z)) return true;
        if (canBurn(level, x, y - 1, z)) return true;
        if (canBurn(level, x, y + 1, z)) return true;
        if (canBurn(level, x, y, z - 1)) return true;
        if (canBurn(level, x, y, z + 1)) return true;

        return false;
    }

    int getFireOdds(Level* level, int x, int y, int z) {
		int odds = 0;
        if (!level->isEmptyTile(x, y, z)) return 0;

        odds = getFlammability(level, x + 1, y, z, odds);
        odds = getFlammability(level, x - 1, y, z, odds);
        odds = getFlammability(level, x, y - 1, z, odds);
        odds = getFlammability(level, x, y + 1, z, odds);
        odds = getFlammability(level, x, y, z - 1, odds);
        odds = getFlammability(level, x, y, z + 1, odds);

        return odds;
    }

	bool tryIgnite(Level* level, int x, int y, int z) {
		int t = level->getTile(x, y, z) & 0xff;
        if (t == Tile::fire->id) return true;
        if (t == 0) {
            level->setTile(x, y, z, Tile::fire->id);
            return true;
        }
        return false;
    }
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE__FireTile_H__*/
