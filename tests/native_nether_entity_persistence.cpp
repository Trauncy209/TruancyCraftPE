#include "world/level/Level.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/material/Material.h"
#include "world/level/tile/Tile.h"
#include "world/level/biome/Biome.h"
#include "world/entity/MobFactory.h"
#include "world/entity/EntityFactory.h"
#include "world/entity/MobCategory.h"
#include "world/entity/projectile/Fireball.h"
#include "world/item/Item.h"
#include "nbt/NbtIo.h"
#include <cassert>
#include <cstdio>
#include <string>
#include <typeinfo>
struct Output : BytesDataOutput {
 FILE* f;explicit Output(const std::string& p):f(fopen(p.c_str(),"wb")){assert(f);}~Output(){assert(fclose(f)==0);}
 void writeBytes(const void* p,int n) override {assert(n>=0);assert(fwrite(p,1,n,f)==size_t(n));}
};
struct Input : BytesDataInput {
 FILE* f;explicit Input(const std::string& p):f(fopen(p.c_str(),"rb")){assert(f);}~Input(){fclose(f);}
 void readBytes(void* p,int n) override {assert(n>=0);assert(fread(p,1,n,f)==size_t(n));}
};
int main(int argc,char** argv) {
 assert(argc==3);bool write=std::string(argv[1])=="write";
 Mth::initMth();Material::initMaterials();MobCategory::initMobCategories();Tile::initTiles();Item::initItems();Biome::initBiomes();
 auto*l=new Level(new MemoryLevelStorage(),"entitypersistence",LevelSettings(12345,GameType::Survival),LGV_ORIGINAL);l->getChunk(1,1);
 for(int id:{32,33,34,35,36,37,38,39,55,85,86}) {
 std::string path=std::string(argv[2])+"/entity-"+std::to_string(id)+".nbt";
 if(write) {
 Entity* e=id<64?static_cast<Entity*>(MobFactory::CreateMob(id,l)):new Fireball(l,id==86);
 assert(e);e->moveTo(24,70,24,0,0);
 if(auto*s=dynamic_cast<Slime*>(e))s->setSlimeSize(4);
 if(auto*m=dynamic_cast<Mob*>(e)){assert(m->health==m->getMaxHealth());m->health=3;m->attackTime=17;}
 if(auto*b=dynamic_cast<Blaze*>(e))b->setCharged(false);
 if(auto*f=dynamic_cast<Fireball*>(e)){f->xPower=.1f;f->yPower=.02f;f->zPower=-.03f;}
 CompoundTag tag;assert(e->save(&tag));Output out(path);NbtIo::write(&tag,&out);delete e;
 } else {
 Input in(path);CompoundTag* t=NbtIo::read(&in);assert(t);
 Entity* e=EntityFactory::loadEntity(t,l);assert(e&&e->getEntityTypeId()==id);
 if(auto*m=dynamic_cast<Mob*>(e)){assert(m->health==3&&m->attackTime==17);}
 if(id==38)assert(dynamic_cast<LavaSlime*>(e));if(id==39)assert(dynamic_cast<Ghast*>(e));if(id==37)assert(dynamic_cast<Blaze*>(e));
 if(auto*s=dynamic_cast<Slime*>(e)){assert(s->getSlimeSize()==4&&s->getMaxHealth()==16);}
 if(auto*f=dynamic_cast<Fireball*>(e)){assert(f->small==(id==86)&&f->xPower==.1f&&f->ownerId==0);}
 printf("PASS disk NBT reload id=%d constructor=%s\n",id,typeid(*e).name());delete e;t->deleteChildren();delete t;
 }
 }
 puts(write?"PASS entity NBT disk write":"ALL ENTITY PERSISTENCE CHECKS PASSED");
}
