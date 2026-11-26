#!/usr/bin/env python3
"""Isolated serial compile/link; never invokes CMake or writes shared build objects.
Usage: python tests/native_nether_presentation_run.py --build ../build-server --case cpu
Use --case models or render with a graphical build. --compile-only performs no execution.
Freshens all owned affected production translation units; untouched dependencies come
from the coordinator's named build, so this is NOT a claim of a fully fresh build.
"""
import argparse, pathlib, shlex, subprocess, os
p=argparse.ArgumentParser();p.add_argument('--build',required=True);p.add_argument('--case',choices=['cpu','models','render'],required=True);p.add_argument('--compile-only',action='store_true');a=p.parse_args()
root=pathlib.Path(__file__).resolve().parents[1];build=pathlib.Path(a.build).resolve()
out=root.parent/'parity-finish'/'presentation-build'/a.case;out.mkdir(parents=True,exist_ok=True)
mem=int(next(x.split()[1] for x in pathlib.Path('/proc/meminfo').read_text().splitlines() if x.startswith('MemAvailable:')))
assert mem>=7*1024*1024,'Need >=7GiB available'
server=(build/'CMakeFiles/tcpe-server.dir/link.txt').exists()
assert a.case=='cpu' or not server
links=[x for x in (build/'CMakeFiles').glob('*.dir/link.txt') if not any(t in x.parent.name for t in ['glad','network'])]
lf=build/'CMakeFiles/tcpe-server.dir/link.txt' if server else next(x for x in links if any(t in x.parent.name.lower() for t in ['minecraft','tcpe']))
flags=dict(x.split(' = ',1) for x in lf.with_name('flags.make').read_text().splitlines() if ' = ' in x)
common=['c++',*shlex.split(flags['CXX_DEFINES']),*shlex.split(flags['CXX_INCLUDES']),'-std=gnu++14','-UNDEBUG','-Wno-narrowing']
link=shlex.split(lf.read_text())
files=['world/level/dimension/HellDimension.cpp','world/entity/monster/PigZombie.cpp'] if server else ['world/level/dimension/HellDimension.cpp','world/entity/monster/PigZombie.cpp','world/level/tile/Tile.cpp','client/renderer/TileRenderer.cpp','client/renderer/entity/EntityRenderDispatcher.cpp']
# Tile.cpp owns wart registration and needs recompilation for changed inline shape.
if server:files.append('world/level/tile/Tile.cpp')
for src in files:
 old=next(x for x in link if x.endswith('/src/'+src+'.o'))
 obj=out/(src.replace('/','_')+'.o')
 cmd=common+['-c',str(root/'src'/src),'-o',str(obj)]
 r=subprocess.run(cmd,cwd=build,capture_output=True,text=True);(out/(obj.name+'.log')).write_text(r.stdout+r.stderr);assert r.returncode==0,r.stderr
 link[link.index(old)]=str(obj)
source=root/'tests'/('native_nether_presentation_'+a.case+'.cpp');obj=out/'fixture.o'
r=subprocess.run(common+['-c',str(source),'-o',str(obj)],cwd=build,capture_output=True,text=True);(out/'compile.log').write_text(r.stdout+r.stderr);assert r.returncode==0,r.stderr
if a.compile_only:print('PASS serial compile only, fresh owned objects and fixture; no link/run');raise SystemExit
main=next(x for x in link if x.endswith(('/src/main.cpp.o','/src/main_dedicated.cpp.o')));link[link.index(main)]=str(obj)
exe=out/'fixture';link[link.index('-o')+1]=str(exe)
r=subprocess.run(link,cwd=build,capture_output=True,text=True);(out/'link.log').write_text(r.stdout+r.stderr);assert r.returncode==0,r.stderr
runtime=out/'runtime';runtime.mkdir(exist_ok=True)
if not (runtime/'data').exists():(runtime/'data').symlink_to(root/'data',target_is_directory=True)
env=dict(os.environ,ALSOFT_DRIVERS='null',LIBGL_ALWAYS_SOFTWARE='1',LD_LIBRARY_PATH=str(root.parent/'release-libs')+':'+os.environ.get('LD_LIBRARY_PATH',''))
cmd=[str(exe)]
if a.case=='render':
 scenes=out/'scenes';scenes.mkdir(exist_ok=True);cmd=['xvfb-run','-a',*cmd,str(scenes)]
r=subprocess.run(cmd,cwd=runtime,env=env,capture_output=True,text=True,timeout=240);(out/'run.log').write_text(r.stdout+r.stderr);print(r.stdout+r.stderr);assert r.returncode==0,r.returncode
