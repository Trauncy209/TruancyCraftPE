#ifndef TCPE_MOB_SPAWNER_TILE_ENTITY_H
#define TCPE_MOB_SPAWNER_TILE_ENTITY_H

#include "TileEntity.h"
#include "../../Level.h"
#include "../../../entity/MobFactory.h"
#include "../../../../nbt/CompoundTag.h"
#include <algorithm>
#include <cmath>

// Native ticking/persisted block entity. Type 5 is reserved for MobSpawner by
// TileEntity's shared factory registration (see GENERATION-INTEGRATION.md).
class MobSpawnerTileEntity : public TileEntity {
public:
    int entityType, spawnDelay, minSpawnDelay, maxSpawnDelay, spawnCount;
    MobSpawnerTileEntity() : TileEntity(TileEntityType::MobSpawner), entityType(MobTypes::Blaze),
        spawnDelay(20), minSpawnDelay(200), maxSpawnDelay(800), spawnCount(4) {}
    bool shouldSave() { return true; }
    static bool supportedType(int t) {
        return t==MobTypes::Blaze || t==MobTypes::PigZombie || t==MobTypes::LavaSlime ||
            t==MobTypes::Ghast || t==MobTypes::Zombie || t==MobTypes::Skeleton ||
            t==MobTypes::Spider || t==MobTypes::Creeper;
    }
    void setEntityType(int t) { if(supportedType(t)) { entityType=t; setChanged(); } }
    void load(CompoundTag* tag) {
        TileEntity::load(tag);
        int t=tag->getInt("EntityType");
        entityType=supportedType(t)?t:MobTypes::Blaze;
        minSpawnDelay=tag->contains("MinSpawnDelay")?std::max(1,std::min(72000,tag->getInt("MinSpawnDelay"))):200;
        maxSpawnDelay=tag->contains("MaxSpawnDelay")?std::max(minSpawnDelay,std::min(72000,tag->getInt("MaxSpawnDelay"))):800;
        maxSpawnDelay=std::max(maxSpawnDelay,minSpawnDelay);
        spawnCount=tag->contains("SpawnCount")?std::max(1,std::min(4,tag->getInt("SpawnCount"))):4;
        spawnDelay=tag->contains("Delay")?std::max(0,std::min(72000,tag->getInt("Delay"))):20;
    }
    bool save(CompoundTag* tag) {
        if(!TileEntity::save(tag)) return false;
        tag->putInt("EntityType",entityType);
        tag->putInt("Delay",spawnDelay);
        tag->putInt("MinSpawnDelay",minSpawnDelay);
        tag->putInt("MaxSpawnDelay",maxSpawnDelay);
        tag->putInt("SpawnCount",spawnCount);
        return true;
    }
    void delay() {
        spawnDelay=minSpawnDelay;
        if(maxSpawnDelay>minSpawnDelay) spawnDelay+=level->random.nextInt(maxSpawnDelay-minSpawnDelay);
        setChanged();
    }
    void tick() {
        if(!level || remove || level->isClientSide || level->difficulty==0 ||
            !level->getNearestPlayer(x+0.5f,y+0.5f,z+0.5f,16.0f)) return;
        if(spawnDelay>0) { --spawnDelay; setChanged(); return; }
        if(level->countInstanceOfBaseType(MobTypes::BaseEnemy)>=60) { delay(); return; }
        int nearby=0;
        for(size_t i=0;i<level->entities.size();++i) {
            Entity* e=level->entities[i];
            if(e && !e->removed && e->isAlive() && e->getEntityTypeId()==entityType &&
                std::fabs(e->x-(x+0.5f))<=8 && std::fabs(e->y-(y+0.5f))<=4 && std::fabs(e->z-(z+0.5f))<=8) ++nearby;
        }
        if(nearby>=6) { delay(); return; }
        bool spawned=false;
        for(int i=0;i<spawnCount && nearby<6;++i) {
            if(level->countInstanceOfBaseType(MobTypes::BaseEnemy)>=60) break;
            Mob* mob=MobFactory::CreateMob(entityType,level);
            if(!mob) { delay(); return; }
            float xx=x+0.5f+(level->random.nextFloat()-level->random.nextFloat())*4;
            float yy=float(y+level->random.nextInt(3)-1);
            float zz=z+0.5f+(level->random.nextFloat()-level->random.nextFloat())*4;
            mob->moveTo(xx,yy,zz,level->random.nextFloat()*360,0);
            const AABB& box=mob->bb;
            bool inside=box.x0>=0 && box.z0>=0 && box.x1<LEVEL_WIDTH && box.z1<LEVEL_DEPTH && box.y0>0 && box.y1<Level::DEPTH-1;
            if(inside && level->getCubes(mob,box).empty() && level->isUnobstructed(box) && !level->containsAnyLiquid(box)) {
                if(level->addEntity(mob)) { ++nearby; spawned=true; continue; }
            }
            delete mob;
        }
        // Failed collision attempts retry next tick, successful batches get the
        // reference 10–40 second delay. Difficulty/proximity never burn cooldown.
        if(spawned) delay();
    }
};
#endif
