#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__PortalTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__PortalTile_H__

#include "Tile.h"
#include "../../entity/MobFactory.h"

class PortalTile : public Tile {
public:
	PortalTile(int id, int tex) : Tile(id, tex, Material::portal) {
		setTicking(true);
	}

	virtual void tick(Level* level, int x, int y, int z, Random* random) {
		// Pig zombie spawn in natural dimension portal (rare)
		if (!level->isClientSide && !level->isJavaServerLevel() && level->difficulty > 0 &&
			level->countInstanceOfBaseType(MobTypes::BaseEnemy) < 60 &&
			level->dimension->isNaturalDimension() && random->nextInt(2000) < level->difficulty) {
			int y0 = y;
			while (y0 > 0 && !level->isSolidBlockingTile(x, y0, z)) y0--;
			if (y0 > 0 && !level->isSolidBlockingTile(x, y0 + 1, z)) {
				Mob* pig = MobFactory::CreateMob(MobTypes::PigZombie, level);
				if (pig) {
					pig->moveTo(x + 0.5f, y0 + 1.1f, z + 0.5f, 0, 0);
					if (!level->getCubes(pig,pig->bb).empty() || !level->isUnobstructed(pig->bb) ||
						level->containsAnyLiquid(pig->bb) || !level->addEntity(pig)) delete pig;
				}
			}
		}
	}

	void animateTick(Level* level,int x,int y,int z,Random* random) override {
		if (level->isJavaServerLevel()) return;
		if (random->nextInt(100)==0)
			level->playSound(x+.5f,y+.5f,z+.5f,"portal.portal",.5f,random->nextFloat()*.4f+.8f);
		const bool alongX=level->getTile(x-1,y,z)==id || level->getTile(x+1,y,z)==id;
		for (int i=0;i<4;++i) {
			float px=x+random->nextFloat(),py=y+random->nextFloat(),pz=z+random->nextFloat();
			float vx=(random->nextFloat()-.5f)*.5f,vy=(random->nextFloat()-.5f)*.5f,vz=(random->nextFloat()-.5f)*.5f;
			const int side=random->nextInt(2)*2-1;
			if (alongX) { pz=z+.5f+.25f*side; vz=random->nextFloat()*2*side; }
			else { px=x+.5f+.25f*side; vx=random->nextFloat()*2*side; }
			level->addParticle("portal",px,py,pz,vx,vy,vz);
		}
	}

	virtual void entityInside(Level* level, int x, int y, int z, Entity* entity) {
		if (level->isJavaServerLevel()) return;
		// This is the key hook: when a player enters a portal block
		// it triggers the dimension switch via Player::isInsidePortal
		if (dynamic_cast<Player*>(entity)) {
			Player* player = static_cast<Player*>(entity);
			if (!player->isInsidePortal && player->portalTime<=0 && player->changingDimensionDelay<=0)
				level->playSound(player,"portal.trigger",1.0f,level->random.nextFloat()*.4f+.8f);
			player->isInsidePortal = true;
		}
	}

	virtual void neighborChanged(Level* level, int x, int y, int z, int type) {
		// Validate portal is still supported by obsidian frame
		// Find the bottom of this portal column
		int yBottom = y;
		while (level->getTile(x, yBottom - 1, z) == id)
			yBottom--;

		// Must have obsidian below
		if (level->getTile(x, yBottom - 1, z) != Tile::obsidian->id) {
			level->setTile(x, y, z, 0);
			return;
		}

		// Must be exactly 3 tall
		int height = 1;
		while (height < 4 && level->getTile(x, yBottom + height, z) == id)
			height++;
		if (height != 3 || level->getTile(x, yBottom + height, z) != Tile::obsidian->id) {
			level->setTile(x, y, z, 0);
			return;
		}

		// Determine orientation
		bool we = level->getTile(x - 1, y, z) == id || level->getTile(x + 1, y, z) == id;
		bool ns = level->getTile(x, y, z - 1) == id || level->getTile(x, y, z + 1) == id;
		if (we && ns) {
			level->setTile(x, y, z, 0);
			return;
		}

		int xd = 0, zd = 1;
		if (we) { xd = 1; zd = 0; }

		// Check that the frame is intact
		if (!(
			(level->getTile(x + xd, y, z + zd) == Tile::obsidian->id && level->getTile(x - xd, y, z - zd) == id) ||
			(level->getTile(x - xd, y, z - zd) == Tile::obsidian->id && level->getTile(x + xd, y, z + zd) == id)
		)) {
			level->setTile(x, y, z, 0);
		}
	}

	// Core portal creation: checks for valid 2x3 obsidian frame and fills interior with portal
	static bool trySpawnPortal(Level* level, int x, int y, int z, bool actuallySpawn) {
		int xd = 0, zd = 0;
		if (level->getTile(x - 1, y, z) == Tile::obsidian->id || level->getTile(x + 1, y, z) == Tile::obsidian->id) xd = 1;
		if (level->getTile(x, y, z - 1) == Tile::obsidian->id || level->getTile(x, y, z + 1) == Tile::obsidian->id) zd = 1;

		if (xd == zd) return false;

		// Find the bottom-left corner
		if (level->getTile(x - xd, y, z - zd) == 0) {
			x -= xd;
			z -= zd;
		}

		// Validate the full frame (2 wide x 4 tall, corners + edges must be obsidian)
		for (int xx = -1; xx <= 2; xx++) {
			for (int yy = -1; yy <= 3; yy++) {
				bool edge = (xx == -1) || (xx == 2) || (yy == -1) || (yy == 3);
				if ((xx == -1 || xx == 2) && (yy == -1 || yy == 3)) continue; // corners

				int t = level->getTile(x + xd * xx, y + yy, z + zd * xx);

				if (edge) {
					if (t != Tile::obsidian->id) return false;
				} else {
					// Interior must be air or fire
					if (t != 0 && t != ((Tile*)Tile::fire)->id) return false;
				}
			}
		}

		if (!actuallySpawn) return true;

		// Fill the 2x3 interior with portal blocks
		const bool previousNoNeighborUpdate = level->noNeighborUpdate;
		level->noNeighborUpdate = true;
		for (int xx = 0; xx < 2; xx++) {
			for (int yy = 0; yy < 3; yy++) {
				level->setTile(x + xd * xx, y + yy, z + zd * xx, Tile::portalTile->id);
			}
		}
		level->noNeighborUpdate = previousNoNeighborUpdate;
		if (previousNoNeighborUpdate) return true;

		// Trigger neighbor updates so the portal tile's tick/entityInside get registered
		for (int xx = 0; xx < 2; xx++) {
			for (int yy = 0; yy < 3; yy++) {
				level->updateNeighborsAt(x + xd * xx, y + yy, z + zd * xx, Tile::portalTile->id);
			}
		}

		return true;
	}

	virtual AABB* getAABB(Level*, int, int, int) { return nullptr; }
	virtual int getResourceCount(Random*) { return 0; }
	virtual bool isSolidRender() { return false; }
	virtual bool isCubeShaped() { return false; }
	virtual int getRenderShape() { return SHAPE_PORTAL; }
	virtual int getRenderLayer() { return 1; }
	virtual int getTexture(int) { return TEXTURE_PORTAL; }
	virtual int getTexture(int, int) { return TEXTURE_PORTAL; }
	virtual bool blocksLight() { return false; }
};

#endif
