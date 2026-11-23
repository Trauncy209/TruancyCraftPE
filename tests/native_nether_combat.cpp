#include "network/RakNetInstance.h"
#include "world/level/Level.h"
#include "world/level/LevelSettings.h"
#include "world/level/dimension/Dimension.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/material/Material.h"
#include "world/level/tile/Tile.h"
#include "world/level/biome/Biome.h"
#include "world/level/MobSpawner.h"
#include "world/entity/MobFactory.h"
#include "world/entity/MobCategory.h"
#include "world/entity/EntityFactory.h"
#include "world/entity/player/Player.h"
#include "world/entity/player/Inventory.h"
#include "world/entity/projectile/Fireball.h"
#include "world/entity/item/ItemEntity.h"
#include "world/item/Item.h"
#include "nbt/CompoundTag.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <map>
static Level* arena(bool nether=false) {
 auto*l=new Level(new MemoryLevelStorage(),"nethercombat",LevelSettings(12345L,GameType::Survival),LGV_ORIGINAL,Dimension::getNew(nether?-1:0));
 static RakNetInstance wire;l->raknetInstance=&wire;
 l->setUpdateLights(false);l->difficulty=2;l->setTime(18000);
 // Finite Level::tick requires a resident 32-block halo. Keep knockback and
 // flight inside that loaded neighborhood so hurt/death timers really advance.
 for(int cx=0;cx<8;++cx)for(int cz=0;cz<8;++cz)l->getChunk(cx,cz);
 for(int x=0;x<64;++x)for(int z=0;z<64;++z){for(int y=64;y<96;++y)l->setTileNoUpdate(x,y,z,0);l->setTileNoUpdate(x,63,z,1);}
 return l;
}
static Player* player(Level*l,float x,float y,float z) {auto*p=new Player(l,false);p->health=20;p->moveTo(x,y,z,0,0);assert(l->addEntity(p));return p;}
static void projectiles(Level*l) { auto list=l->entities;for(auto*e:list)if(dynamic_cast<Fireball*>(e)&&!e->removed)l->tick(e,true); }
int main() {
 setbuf(stdout,nullptr);Mth::initMth();Material::initMaterials();MobCategory::initMobCategories();Tile::initTiles();Item::initItems();Biome::initBiomes();
 {
 auto*l=arena();auto*p=player(l,28,64,24);auto*b=new Blaze(l);b->moveTo(16,64,24,0,0);l->addEntity(b);
 auto*f=new Fireball(l,b,12,0,0,true);f->setPos(16,64.9f,24);l->addEntity(f);
 for(int i=0;i<60&&!f->removed;++i)l->tick(f,true);
 printf("aimed small ball x=%f y=%f hp=%d removed=%d player pickable=%d immunity=%d\n",f->x,f->y,p->health,f->removed,p->isPickable(),p->isFireImmune());assert(f->removed&&p->health<20);
 puts("PASS exact-aim small-fireball swept player hit");
 }
 {
 auto*l=arena();auto*p=player(l,28,64,24);auto*b=new Blaze(l);b->moveTo(16,64,24,0,0);l->addEntity(b);
 assert(b->health==20);b->random.setSeed(1);b->setAttackTarget(p);
 bool projectileDamage=false;
 auto tickBlaze=[&](){l->tick(b,true);int before=p->health;projectiles(l);if(p->health<before)projectileDamage=true;};
 for(int i=0;i<50;++i)tickBlaze();assert(b->isCharged());
 CompoundTag chargedTag;assert(b->save(&chargedTag));auto*chargedCopy=new Blaze(l);assert(chargedCopy->load(&chargedTag)&&chargedCopy->isCharged()&&chargedCopy->attackTime==b->attackTime);delete chargedCopy;
 int early=0;for(auto*e:l->entities)if(dynamic_cast<Fireball*>(e))++early;assert(early==0);
 for(int i=0;i<40;++i)tickBlaze();
 int volleys=0;for(auto*e:l->entities)if(dynamic_cast<Fireball*>(e))++volleys;
 printf("blaze initial volley projectiles=%d\n",volleys);assert(volleys==3);
 // Seeded Gaussian spread; at most one additional charge/cooldown cycle.
 // Damage must arrive through projectile ticks, never a direct hurt call.
 for(int i=0;i<120 && p->health==20;++i)tickBlaze();
 printf("blaze sustained player hp=%d blaze=%f,%f,%f target=%p time=%d\n",p->health,b->x,b->y,b->z,(void*)b->getAttackTarget(),b->attackTime);if(p->health==20)for(auto*e:l->entities)if(auto*f=dynamic_cast<Fireball*>(e))printf("shot pos=%f,%f,%f power=%f,%f,%f removed=%d\n",f->x,f->y,f->z,f->xPower,f->yPower,f->zPower,f->removed);assert(p->health<20&&projectileDamage);
 int hp=b->health;b->onFire=100;for(int i=0;i<25;++i)l->tick(b,true);assert(b->health==hp);
 puts("PASS Blaze tick charge/three aimed projectiles/player damage/fire immunity");
 }
 {
 auto*l=arena();auto*p=player(l,32,70,24);auto*g=new Ghast(l);g->moveTo(16,70,24,0,0);l->addEntity(g);
 assert(g->health==10&&g->bbWidth==4);g->random.setSeed(42);float initialY=g->y;
 for(int i=0;i<45;++i){l->tick(g,true);projectiles(l);}
 int balls=0;for(auto*e:l->entities)if(auto*f=dynamic_cast<Fireball*>(e)){assert(!f->small);++balls;}
 printf("ghast balls=%d hp=%d y=%f\n",balls,p->health,g->y);assert(balls==1);assert(p->health<20);assert(std::fabs(g->y-initialY)<16);
 puts("PASS Ghast real flight/charged shot/collision/player damage");
 }
 {
 auto*l=arena();auto*p=player(l,40,64,24);auto*b=new Blaze(l);b->moveTo(16,64,24,0,0);l->addEntity(b);
 for(int y=64;y<69;++y)for(int z=20;z<29;++z)l->setTileNoUpdate(28,y,z,1);
 auto*f=new Fireball(l,b,24,0,0,true);f->setPos(18,65,24);l->addEntity(f);
 for(int i=0;i<70&&!f->removed;++i)l->tick(f,true);
 assert(f->removed&&p->health==20);assert(l->getTile(28,65,24)==1);
 auto*immune=new Blaze(l);immune->moveTo(24,64,16,0,0);l->addEntity(immune);
 auto*small=new Fireball(l,b,8,0,-8,true);small->setPos(16,65,16);small->xPower=.1f;small->zPower=0;small->yPower=0;l->addEntity(small);
 for(int i=0;i<50&&!small->removed;++i)l->tick(small,true);
 assert(small->removed&&immune->health==20&&immune->onFire==0);
 puts("PASS block ray collision/occlusion/small-fireball immunity");
 }
 {
 auto*l=arena();auto*p=player(l,32,70,24);auto*g=new Ghast(l);g->moveTo(16,70,24,0,0);l->addEntity(g);
 for(int y=70;y<75;++y)for(int z=22;z<27;++z)l->setTileNoUpdate(28,y,z,3);
 auto*f=new Fireball(l,g,16,0,0,false);f->setPos(22,72,24);l->addEntity(f);
 for(int i=0;i<60&&!f->removed;++i)l->tick(f,true);
 assert(f->removed&&l->getTile(28,72,24)!=3);
 // Player attacks the actual pickable entity, redirecting its motion and owner.
 auto*returnBall=new Fireball(l,g,1,0,0,false);returnBall->setPos(23,72,24);l->addEntity(returnBall);
 p->yRot=90;p->xRot=0;p->attack(returnBall);assert(returnBall->ownerId==p->entityId&&returnBall->xd<-.9f);
 for(int i=0;i<20&&!returnBall->removed;++i)l->tick(returnBall,true);
 assert(returnBall->removed&&g->health<=0);
 puts("PASS large-fireball block grief/explosion/player attack reflection/return-to-sender");
 }
 {
 auto*l=arena();auto*p=player(l,24,64,24);auto*a=new PigZombie(l);auto*b=new PigZombie(l);
 a->moveTo(25,64,24,0,0);b->moveTo(27,64,24,0,0);l->addEntity(a);l->addEntity(b);
 for(int i=0;i<85;++i){l->tick(a,true);l->tick(b,true);}assert(p->health==20);assert(!a->getAttackTarget()&&!b->getAttackTarget());
 p->attack(a);assert(a->getAttackTarget()==p&&b->getAttackTarget()==p);
 CompoundTag angryTag;assert(a->save(&angryTag)&&angryTag.getShort("Anger")>0);auto*angryCopy=new PigZombie(l);assert(angryCopy->load(&angryTag));CompoundTag angryRestored;assert(angryCopy->save(&angryRestored));assert(angryRestored.getShort("Anger")==angryTag.getShort("Anger")&&angryCopy->health==a->health);delete angryCopy;
 a->moveTo(25,64,24,0,0);b->moveTo(26,64,24,0,0);
 for(int i=0;i<10;++i){l->tick(a,true);l->tick(b,true);}
 assert(p->health<20);assert(a->getCarriedItem()->id==Item::sword_gold->id);
 puts("PASS PigZombie neutral ticks/player attack/group retaliation/equipment");
 }
 {
 auto*l=arena();auto*p=player(l,24,64,24);auto*s=new LavaSlime(l);s->setSlimeSize(4);s->moveTo(25,64,24,0,0);l->addEntity(s);
 assert(s->health==16&&std::fabs(s->bbWidth-2.4f)<.001f);
 bool jumped=false;for(int i=0;i<140;++i){l->tick(s,true);if(s->yd>0.4f)jumped=true;}
 assert(jumped);s->moveTo(24.5f,64,24,0,0);l->tick(s,true);assert(p->health<20);
 ItemInstance sword(Item::sword_emerald,1);p->inventory->add(&sword);p->inventory->selectSlot(0);
 assert(p->inventory->getSelected()&&p->inventory->getSelected()->id==Item::sword_emerald->id);
 assert(p->inventory->getAttackDamage(s)>1);
 for(int hits=0;s->health>0&&hits<30;++hits){p->attack(s);for(int i=0;i<21;++i)l->tick(s,true);}
 printf("magma kill hp=%d player=%d removed=%d armor=%d pos=%f,%f,%f invulnerable=%d ticks=%d\n",s->health,p->health,s->removed,s->getArmorValue(),s->x,s->y,s->z,s->invulnerableTime,s->tickCount);assert(s->health<=0);int children=0;for(auto*e:l->entities)if(e!=s&&!e->removed)if(auto*c=dynamic_cast<LavaSlime*>(e)){assert(c->getSlimeSize()==2&&c->health==4);++children;}
 printf("magma split children=%d\n",children);assert(children>=2&&children<=4);
 puts("PASS magma size/health/hitbox/jump/contact/player attack/death split");
 }
 {
 auto*l=arena();for(int id:{36,37,38,39,55}) {
 auto*m=MobFactory::CreateMob(id,l);assert(m&&m->health==m->getMaxHealth());
 if(auto*s=dynamic_cast<Slime*>(m))s->setSlimeSize(4);
 m->moveTo(24,64,24,0,0);m->health=3;CompoundTag t;assert(m->save(&t));
 auto*e=EntityFactory::loadEntity(&t,l);auto*r=dynamic_cast<Mob*>(e);
 assert(r&&r->getEntityTypeId()==id&&r->health==3);
 if(auto*s=dynamic_cast<Slime*>(r))assert(s->getSlimeSize()==4&&s->getMaxHealth()==16);
 delete m;delete e;
 }puts("PASS factory save/load actual constructor types/damaged health/magma size");
 }
 {
 auto*l=arena();auto*p=player(l,24,64,24);p->abilities.invulnerable=true;
 ItemInstance sword(Item::sword_emerald,1);p->inventory->add(&sword);p->inventory->selectSlot(0);
 for(int id:{36,37,38,39,55})for(int n=0;n<12;++n) {
 auto*m=MobFactory::CreateMob(id,l);m->random.setSeed(n+500);
 if(auto*s=dynamic_cast<Slime*>(m))s->setSlimeSize(id==55?1:2);
 m->moveTo(25,64,24,0,0);assert(l->addEntity(m));
 for(int hits=0;m->health>0&&hits<30;++hits){p->attack(m);for(int i=0;i<21;++i)l->tick(m,true);}
 assert(m->health<=0);
 }
 std::map<int,int> loot;for(auto*e:l->entities)if(auto*d=dynamic_cast<ItemEntity*>(e))loot[d->item.id]+=d->item.count;
 for(int id:{367,371,369,370,289,378,341}){printf("loot item=%d count=%d\n",id,loot[id]);assert(loot[id]>0);}
 puts("PASS player attack/tick death loot: flesh/nuggets/rods/tears/powder/cream/slimeballs");
 }
 {
 auto*l=arena(true);auto*p=player(l,32,65,32);assert(l->dimension->id==-1);
 l->difficulty=0;assert(MobSpawner::tick(l,true,true)==0);
 l->difficulty=2;int spawned=0;
 for(int i=0;i<200;++i)spawned+=MobSpawner::tick(l,true,true);
 std::map<std::pair<int,int>,int> counts;
 for(auto*e:l->entities)if(e!=p&&!e->removed&&e->isMob()) {
 int id=e->getEntityTypeId();assert(id==36||id==38||id==39);
 assert(e->x>=3&&e->z>=3&&e->x<253&&e->z<253&&e->y>=1&&e->bb.y1<128);
 assert(e->distanceToSqr(p)>=24*24);assert(l->getCubes(e,e->bb).empty());
 assert((++counts[{Mth::floor(e->x/16),Mth::floor(e->z/16)}]<=4));
 }printf("natural Nether spawned=%d\n",spawned);assert(spawned>0);
 puts("PASS natural Nether difficulty/dimension/collision/space/chunk cap/bounds");
 }
 puts("ALL NATIVE NETHER COMBAT CHECKS PASSED");
}
