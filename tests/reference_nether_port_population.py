from pathlib import Path
import re
r=Path('/home/truancy/storage-main/RecoveredProjects/4jcraft/Minecraft.World')
o=Path('src/world/level/levelgen/NetherReferencePopulation.h')
def method(n):
 s=(r/(n+'.cpp')).read_text(); start=s.index('bool '+n+'::place('); b=s.index('{',start); i=b+1; d=1
 while d:
  d+=(s[i]=='{')-(s[i]=='}');i+=1
 return s[b:i]
s='''#pragma once
#include "NetherReferenceTerrain.h"
namespace ReferenceNether {
// Pinned no-game-rule-schematics profile. Scratch-world orchestration remains a
// finite TCPE adaptation, not a claim of full reference population equivalence.
static const float PopulationPI=3.141592654f;
'''
for cls,name in [('HellSpringFeature','spring'),('HellFireFeature','fire'),('LightGemFeature','glow'),('OreFeature','ore')]:
 body=method(cls)
 if name=='spring':
  body=body.replace('        level->setInstaTick(true);','        // Reference immediate lava tick requires a live scheduler; see integration gaps.').replace('        Tile::tiles[tile]->tick(level, x, y, z, random);','').replace('        level->setInstaTick(false);','')
 if name=='ore':
  body=re.sub(r'\s*PIXBeginNamedEvent\([^\n]+','',body).replace('\tPIXEndNamedEvent();','')
  start=body.index('    LevelGenerationOptions') if '    LevelGenerationOptions' in body else body.index('\tLevelGenerationOptions')
  end=body.index('    for (int d',start)
  body=body[:start]+body[end:]
  start=body.index('\t\t// 4J Stu Added to stop ore');end=body.index('\t\t// A large %',start)
  body=body[:start]+body[end:]
  body=body.replace('level->setTileNoUpdateNoLightCheck','level->setTileNoUpdate')
 body=body.replace('PI','PopulationPI')
 # Translate reference constants to numeric native IDs, not candidate defaults.
 ids={'hellRock_Id':87,'fire_Id':51,'lightGem_Id':89}
 for k,v in ids.items():body=body.replace('Tile::'+k,str(v))
 args=', int tile' if name=='spring' else (', int tile, int count, int targetTile' if name=='ore' else '')
 s+='template<class World> bool '+name+'(World* level, Random* random, int x, int y, int z'+args+')\n'+body+'\n'
s+='''template<class World> void mushroom(World* level,Random* random,int x,int y,int z,int tile) {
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
'''
o.write_text(s)
