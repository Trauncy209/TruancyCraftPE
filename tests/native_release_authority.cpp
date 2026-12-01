#define main existing_inventory_case_main
#include "native_inventory_transactions_integration.cpp"
#undef main
#include "../src/network/packet/RemoveBlockPacket.h"
#include "../src/network/packet/SetHealthPacket.h"
#include "../src/network/packet/InteractPacket.h"
#include "../src/world/entity/projectile/Fireball.h"
#include "../src/world/entity/animal/Pig.h"
static int checks=0;
static void pass(const char* name){++checks;printf("PASS %s\n",name);fflush(stdout);}
static ServerPlayer* target(Fixture* f,float x,float y){auto* p=new ServerPlayer(f->game,f->level);p->moveTo(x,y,1.5,0,0);f->level->addEntity(p);p->health=20;p->invulnerableTime=0;return p;}
static void shot(bool deny,bool unknown){
 auto* f=new Fixture();auto* p=target(f,10,80);f->level->adventureSettings.noPvP=deny;
 Fireball ball(f->level,false);if(!unknown)assert(ball.hurt(f->player,1));ball.setPos(8,80.9f,1.5f);ball.xd=3;ball.yd=ball.zd=0;ball.tick();assert(ball.removed);assert(deny?p->health==20:p->health<20);
 pass(deny?(unknown?"unknown-owner fireball respects noPvP":"reflected fireball and explosion respect noPvP"):"unrestricted reflected fireball still damages");
}
int main(){Material::initMaterials();Tile::initTiles();Item::initItems();MobCategory::initMobCategories();Biome::initBiomes();
 auto* f=new Fixture();f->player->inventoryV1=false;
 f->level->setTile(100,70,1,Tile::rock->id);RemoveBlockPacket far(f->player,100,70,1);f->server->handle(f->player->owner,&far);assert(f->level->getTile(100,70,1)==Tile::rock->id);pass("legacy remote block edit rejected");
 f->level->setTile(2,70,1,Tile::unbreakable->id);RemoveBlockPacket bedrock(f->player,2,70,1);f->server->handle(f->player->owner,&bedrock);assert(f->level->getTile(2,70,1)==Tile::unbreakable->id);pass("legacy bedrock protected");
 f->level->setTile(2,70,1,Tile::rock->id);RemoveBlockPacket near(f->player,2,70,1);f->server->handle(f->player->owner,&near);assert(f->level->getTile(2,70,1)==0);pass("legitimate legacy nearby mining works");
 f->level->setTile(2,70,1,Tile::rock->id);f->level->adventureSettings.immutableWorld=true;f->server->handle(f->player->owner,&near);assert(f->level->getTile(2,70,1)==Tile::rock->id);f->level->adventureSettings.immutableWorld=false;pass("legacy immutable world protected");
 f->player->inventoryV1=true;f->player->health=2;SetHealthPacket heal(-128);f->server->handle(f->player->owner,&heal);assert(f->player->health==2);pass("negotiated client cannot upload healing");
 f->player->heal(4);assert(f->player->health==6);pass("server healing still works");f->player->inventoryV1=false;f->server->handle(f->player->owner,&heal);assert(f->player->health==20);pass("legacy health protocol preserved");
 auto* distant=target(f,100,70);InteractPacket attack(InteractPacket::Attack,f->player->entityId,distant->entityId);f->server->handle(f->player->owner,&attack);assert(distant->health==20);pass("remote melee rejected");
 auto* close=target(f,3,70);InteractPacket local(InteractPacket::Attack,f->player->entityId,close->entityId);f->server->handle(f->player->owner,&local);assert(close->health<20);pass("nearby melee still works");
 shot(true,false);shot(true,true);shot(false,false);
 auto* policy=new Fixture();Pig pig(policy->level);policy->level->adventureSettings.noPvM=true;int before=pig.health;assert(!pig.hurt(policy->player,3)&&pig.health==before);pass("native noPvM protects mobs from owned damage");
 printf("CHECKS %d\n",checks);return 0;}
