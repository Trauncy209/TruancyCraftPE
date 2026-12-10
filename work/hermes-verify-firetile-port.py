#!/usr/bin/env python3
"""Port full 4jcraft fire spread mechanics into FireTile.h + add FireSpread toggle gate."""
import re, sys

path = "src/world/level/tile/FireTile.h"
src = open(path).read()
orig = src

# 1. Add FireSpread.h include
src = src.replace(
    '#include "../WeatherEcology.h"\n',
    '#include "../WeatherEcology.h"\n#include "../dimension/FireSpread.h"\n',
    1
)

# 2. Complete the flammable list (4jcraft parity: add fence, stairs_wood, tallgrass)
src = src.replace(
    '        setFlammable(Tile::cloth->id, FLAME_EASY, BURN_EASY);\n',
    '        setFlammable(Tile::cloth->id, FLAME_EASY, BURN_EASY);\n'
    '        setFlammable(Tile::fence->id, FLAME_HARD, BURN_MEDIUM);\n'
    '        setFlammable(Tile::stairs_wood->id, FLAME_HARD, BURN_MEDIUM);\n'
    '        setFlammable(Tile::tallgrass->id, FLAME_INSTANT, BURN_INSTANT);\n',
    1
)

# 3. Replace the spread section: age-based odds + FireSpread toggle gate + setTileAndData
old_spread = """        if (age % 2 == 0 && age > 2) {
            checkBurn(level, x + 1, y, z, 300, random);
            checkBurn(level, x - 1, y, z, 300, random);
            checkBurn(level, x, y - 1, z, 250, random);
            checkBurn(level, x, y + 1, z, 250, random);
            checkBurn(level, x, y, z - 1, 300, random);
            checkBurn(level, x, y, z + 1, 300, random);

            for (int xx = x - 1; xx <= x + 1; xx++) {
                for (int zz = z - 1; zz <= z + 1; zz++) {
                    for (int yy = y - 1; yy <= y + 4; yy++) {
                        if (xx == x && yy == y && zz == z) continue;

                        int rate = 100;
                        if (yy > y + 1) {
                            rate += ((yy - (y + 1)) * 100);
                        }

                        int odds = getFireOdds(level, xx, yy, zz);
                        if (odds > 0 && random->nextInt(rate) <= odds) {
                            level->setTile(xx, yy, zz, this->id);
                        }
                    }
                }
            }
        }
        if (age == 15) {
            checkBurn(level, x + 1, y, z, 1, random);
            checkBurn(level, x - 1, y, z, 1, random);
            checkBurn(level, x, y - 1, z, 1, random);
            checkBurn(level, x, y + 1, z, 1, random);
            checkBurn(level, x, y, z - 1, 1, random);
            checkBurn(level, x, y, z + 1, 1, random);
        }"""

new_spread = """        // 4jcraft parity: checkBurnOut (age-gated ignition) on all 6 neighbors.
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
        }"""

assert old_spread in src, "spread section not found"
src = src.replace(old_spread, new_spread, 1)

# 4. Replace checkBurn with checkBurnOut (4jcraft age-gated version)
old_checkburn = """    void checkBurn(Level* level, int x, int y, int z, int chance, Random* random) {
\t\tint tile = level->getTile(x, y, z) & 0xff;
\t\tif (tile <= 0 || tile >= Tile::NUM_BLOCK_TYPES) return;
\t\tint odds = burnOdds[tile];
        if (random->nextInt(chance) < odds) {
            bool wasTnt = tile == Tile::tnt->id;
            if (random->nextInt(2) == 0) {
                level->setTile(x, y, z, this->id);
            } else {
                level->setTile(x, y, z, 0);
            }
            if (wasTnt) {
                Tile::tnt->destroy(level, x, y, z, 0);
            }
        }
    }"""

new_checkburnout = """    // 4jcraft parity: age-gated ignition. Burning blocks have a 5/(age+10)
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
    }"""

assert old_checkburn in src, "checkBurn not found"
src = src.replace(old_checkburn, new_checkburnout, 1)

open(path, "w").write(src)
print(f"FireTile.h: {len(orig)} -> {len(src)} bytes, 4 edits applied")