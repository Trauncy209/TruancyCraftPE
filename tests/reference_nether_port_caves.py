from pathlib import Path
p=Path('src/world/level/levelgen/NetherReferenceTerrain.cpp')
s=p.read_text(); at=s.rfind('}')
r=Path('/home/truancy/storage-main/RecoveredProjects/4jcraft/Minecraft.World/LargeHellCaveFeature.cpp').read_text()
r='\n'.join(l for l in r.splitlines() if not l.startswith('#include')).replace('LargeHellCaveFeature::','Caves::')
extra='''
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
'''
p.write_text(s[:at]+extra+r+'\n'+s[at:])
