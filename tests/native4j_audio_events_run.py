#!/usr/bin/env python3
"""Serial fresh owned entity objects + existing coordinator server dependencies."""
import pathlib,shlex,subprocess,os,argparse
parser=argparse.ArgumentParser();parser.add_argument('--case',choices=['events','combat'],default='events');args=parser.parse_args()
root=pathlib.Path(__file__).resolve().parents[1];build=root.parent/'build-server';out=root.parent/'parity-finish/audio-build'/args.case;out.mkdir(parents=True,exist_ok=True)
lf=build/'CMakeFiles/tcpe-server.dir/link.txt'
flags=dict(x.split(' = ',1) for x in lf.with_name('flags.make').read_text().splitlines() if ' = ' in x)
common=['c++',*shlex.split(flags['CXX_DEFINES']),*shlex.split(flags['CXX_INCLUDES']),'-std=gnu++14','-UNDEBUG','-Wno-narrowing']
link=shlex.split(lf.read_text())
for name in ['Blaze','Ghast','Slime']:
    mem=int(next(l.split()[1] for l in pathlib.Path('/proc/meminfo').read_text().splitlines() if l.startswith('MemAvailable:')));assert mem>=7*1024*1024
    src='world/entity/monster/'+name+'.cpp';obj=out/(name+'.o')
    r=subprocess.run(common+['-c',str(root/'src'/src),'-o',str(obj)],cwd=build,text=True,capture_output=True)
    (out/(name+'.log')).write_text(r.stdout+r.stderr);assert r.returncode==0,r.stderr
    old=next(x for x in link if x.endswith('/src/'+src+'.o'));link[link.index(old)]=str(obj)
fixture='native4j_audio_events.cpp' if args.case=='events' else 'native_nether_combat.cpp'
obj=out/'fixture.o';r=subprocess.run(common+['-c',str(root/'tests'/fixture),'-o',str(obj)],cwd=build,text=True,capture_output=True)
(out/'compile.log').write_text(r.stdout+r.stderr);assert r.returncode==0,r.stderr
main=next(x for x in link if x.endswith('/src/main_dedicated.cpp.o'));link[link.index(main)]=str(obj)
exe=out/'fixture';link[link.index('-o')+1]=str(exe)
r=subprocess.run(link,cwd=build,text=True,capture_output=True);(out/'link.log').write_text(r.stdout+r.stderr);assert r.returncode==0,r.stderr
runtime=out/'runtime';runtime.mkdir(exist_ok=True)
r=subprocess.run([str(exe)],cwd=runtime,text=True,capture_output=True,timeout=180)
(out/'run.log').write_text(r.stdout+r.stderr);print(r.stdout+r.stderr);assert r.returncode==0,r.returncode
