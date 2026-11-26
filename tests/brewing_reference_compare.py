#!/usr/bin/env python3
"""Execute pinned 4jcraft brewing bodies against production PotionBrewing.
No reference or shared build writes. Generates and compiles a standalone -j1 test
in --output, with tiny effect-descriptor/platform stubs (not a reference game).
"""
import argparse
import pathlib
import subprocess
import hashlib
p=argparse.ArgumentParser()
p.add_argument('--reference',default='/home/truancy/storage-main/RecoveredProjects/4jcraft')
p.add_argument('--output',required=True)
a=p.parse_args()
root=pathlib.Path(__file__).resolve().parents[1]
ref=pathlib.Path(a.reference)/'Minecraft.World/PotionBrewing.cpp'
s=ref.read_text()
def body(name):
    start=s.index('PotionBrewing::'+name+'(')
    start=s.rfind('\n',0,start)+1
    opening=s.index('{',start)
    depth=0
    for pos in range(opening,len(s)):
        if s[pos]=='{':depth+=1
        if s[pos]=='}':
            depth-=1
            if depth==0:return s[start:pos+1].replace('PotionBrewing::','ReferenceBrewing::')
    raise RuntimeError(name)
scaffold=r'''
#include "world/item/alchemy/PotionBrewing.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <cmath>
#include <cstdio>
#include <cstdlib>
using namespace std;
#define _SIMPLIFIED_BREWING 1
#define AUTO_VAR(n,v) auto n=v
struct SharedConstants {static const int TICKS_PER_SECOND=20;};
struct Math {static long long round(double d) {return (long long)floor(d+.5);}};
struct MobEffectInstance {
 int id,duration,amp;
 MobEffectInstance(int i,int d,int a):id(i),duration(d),amp(a){}
 int getId(){return id;} int getAmplifier(){return amp;}
};
struct MobEffect {
 static const int NUM_EFFECTS=32;
 static MobEffect* effects[NUM_EFFECTS];
 static MobEffect *regeneration,*movementSpeed,*fireResistance,*heal,*poison,*weakness,*harm,*movementSlowdown,*damageBoost,*nightVision,*invisibility,*digSpeed,*damageResistance;
 int id;double modifier;
 MobEffect(int i,double m=1):id(i),modifier(m){effects[i]=this;}
 int getId(){return id;} bool isDisabled(){return false;}
 bool isInstantenous(){return id==6||id==7;}
 double getDurationModifier(){return modifier;}
};
MobEffect* MobEffect::effects[32]={};
#define EFFECT(name,id,modifier) MobEffect* MobEffect::name=new MobEffect(id,modifier);
EFFECT(regeneration,10,.25) EFFECT(movementSpeed,1,1) EFFECT(fireResistance,12,1)
EFFECT(heal,6,1) EFFECT(poison,19,.25) EFFECT(weakness,18,.5)
EFFECT(harm,7,.5) EFFECT(movementSlowdown,2,.5) EFFECT(damageBoost,5,1)
EFFECT(nightVision,16,1) EFFECT(invisibility,14,1) EFFECT(digSpeed,3,1.5)
EFFECT(damageResistance,11,1)
struct ReferenceBrewing {
 typedef unordered_map<int,wstring> intStringMap;
 static intStringMap potionEffectDuration,potionEffectAmplifier;
 static const int NO_COUNT=0,THROWABLE_MASK=16384,BREW_MASK=0x7fff;
 static void staticCtor();
 static bool isLit(int,int);
 static int isBit(int,int),isNotBit(int,int);
 static int constructParsedValue(bool,bool,bool,int,int,int,int);
 static int parseEffectFormulaValue(const wstring&,int,int,int);
 static vector<MobEffectInstance*>* getEffects(int,bool);
 static int applyBrewBit(int,int,bool,bool,bool);
 static int applyBrew(int,const wstring&);
};
ReferenceBrewing::intStringMap ReferenceBrewing::potionEffectDuration,ReferenceBrewing::potionEffectAmplifier;
'''
# Copy the actual formula strings, not candidate expectations.
import re
formulas=re.findall(r'const wstring PotionBrewing::MOD_(\w+) = L"([^"]*)"',s)
first={}
for name,formula in formulas:first.setdefault(name,formula)
rows=[(372,'NETHERWART'),(353,'SUGAR'),(370,'GHASTTEARS'),(375,'SPIDEREYE'),(376,'FERMENTEDEYE'),(382,'SPECKLEDMELON'),(377,'BLAZEPOWDER'),(396,'GOLDENCARROT'),(378,'MAGMACREAM'),(331,'REDSTONE'),(348,'GLOWSTONE'),(289,'GUNPOWDER')]
code=scaffold+'\n'.join(body(n) for n in ['staticCtor','isLit','isBit','isNotBit','constructParsedValue','parseEffectFormulaValue','getEffects','applyBrewBit','applyBrew'])
code+='\nstruct Row {int id;const wchar_t* formula;};\nRow rows[]={'+','.join('{%d,L"%s"}'%(i,first[n]) for i,n in rows)+'};\n'
# Execute the stand's real brewability predicate too; cache pointer identity is
# observable here (equivalent effects at different damage values still brew).
stand_source=(pathlib.Path(a.reference)/'Minecraft.World/BrewingStandTileEntity.cpp').read_text()
start=stand_source.index('bool BrewingStandTileEntity::isBrewable()')
end=stand_source.index('\nvoid BrewingStandTileEntity::doBrew()',start)
predicate=stand_source[start:end].replace('BrewingStandTileEntity::','RefStand::').replace('PotionBrewing::SIMPLIFIED_BREWING','true')
code+=r'''
#include <memory>
#include <algorithm>
#define NORMALISE_POTION_AUXVAL(aux) ((aux)&0x60ff)
struct ItemInstance {int id,count,aux;int getAuxValue(){return aux;}};
struct PotionItem {
 unordered_map<int,vector<MobEffectInstance*>*> cache;
 static bool isThrowable(int b){return (b&16384)!=0;}
 vector<MobEffectInstance*>* getMobEffects(int b) {
  auto it=cache.find(b);if(it!=cache.end())return it->second;
  auto* result=ReferenceBrewing::getEffects(b,false);if(result)cache[b]=result;return result;
 }
};
struct Item {
 static const int potion_Id=373,bucket_water_Id=326,netherStalkSeeds_Id=372,glassBottle_Id=374;
 static Item* items[512];static PotionItem* potion;
 int id;bool hasPotionBrewingFormula(){return *PotionBrewing::formula(id)!=0;}
};
Item* Item::items[512]={};PotionItem* Item::potion=new PotionItem();
struct RefStand {
 static const int INGREDIENT_SLOT=3;
 shared_ptr<ItemInstance> items[4];
 bool isBrewable();
 int applyIngredient(int b,shared_ptr<ItemInstance> i) {
  for(const Row& r:rows)if(r.id==i->id)return ReferenceBrewing::applyBrew(b,r.formula);
  return b;
 }
};
'''+predicate
code+=r'''
int main() {
 ReferenceBrewing::staticCtor();unsigned checks=0;
 for(int id=0;id<512;++id){Item::items[id]=new Item();Item::items[id]->id=id;}
 RefStand stand;stand.items[0]=make_shared<ItemInstance>();stand.items[0]->id=373;stand.items[0]->count=1;
 stand.items[3]=make_shared<ItemInstance>();stand.items[3]->count=1;
 for(int brew=0;brew<32768;++brew) {
  for(const Row& row:rows) {
   const int expected=ReferenceBrewing::applyBrew(brew,row.formula)&0x60ff;
   const int actual=PotionBrewing::mix(brew,row.id);
   if(expected!=actual) {printf("FAIL mix brew=%d ingredient=%d expected=%d actual=%d\n",brew,row.id,expected,actual);return 1;}
   ++checks;
   stand.items[0]->aux=brew;stand.items[3]->id=row.id;
   const bool brewable=stand.isBrewable();
   if(PotionBrewing::changes(brew,row.id)!=brewable) {
    printf("FAIL brewability brew=%d ingredient=%d expected=%d actual=%d\n",brew,row.id,brewable,PotionBrewing::changes(brew,row.id));return 1;
   }
   ++checks;
  }
  vector<MobEffectInstance*>* expected=ReferenceBrewing::getEffects(brew,false);
  const auto actual=PotionBrewing::effects(brew);
  size_t n=expected?expected->size():0;
  if(actual.size()!=n) {printf("FAIL effect count brew=%d expected=%zu actual=%zu\n",brew,n,actual.size());return 1;}
  for(size_t i=0;i<n;++i) {
   const auto* e=(*expected)[i];
   if(actual[i].id!=e->id||actual[i].duration!=e->duration||actual[i].amplifier!=e->amp) {
    printf("FAIL effect brew=%d expected=%d/%d/%d actual=%d/%d/%d\n",brew,e->id,e->duration,e->amp,actual[i].id,actual[i].duration,actual[i].amplifier);return 1;
   }
   delete e;
  }
  delete expected;++checks;
 }
 printf("PASS %u exhaustive reference-body recipe/effect comparisons\n",checks);
}
'''
out=pathlib.Path(a.output).resolve();out.mkdir(parents=True,exist_ok=True)
(out/'reference_compare.cpp').write_text(code)
print('Reference source SHA256:',hashlib.sha256(ref.read_bytes()).hexdigest(),flush=True)
subprocess.run(['c++','-std=c++14','-O0','-I'+str(root/'src'),str(out/'reference_compare.cpp'),str(root/'src/world/item/alchemy/PotionBrewing.cpp'),'-o',str(out/'reference_compare')],check=True)
subprocess.run([str(out/'reference_compare')],check=True)
