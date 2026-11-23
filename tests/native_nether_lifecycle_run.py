#!/usr/bin/env python3
"""Link assertions against the real client objects; no duplicated gameplay code.
Usage: python3 tests/native_nether_lifecycle_run.py [../build-lifecycle]
"""
from pathlib import Path
import json, os, shlex, subprocess, sys, tempfile
candidate=Path(__file__).resolve().parents[1]
audit=candidate.parent
build=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else audit/'build-lifecycle'
flags=dict(line.split(' = ',1) for line in (build/'CMakeFiles/MinecraftPE.dir/flags.make').read_text().splitlines() if ' = ' in line)
link=shlex.split((build/'CMakeFiles/MinecraftPE.dir/link.txt').read_text())
link.remove('CMakeFiles/MinecraftPE.dir/src/main.cpp.o')
results=[]
def run(name,argv,cwd,timeout=240):
    result=subprocess.run(argv,cwd=cwd,env={**os.environ,'ALSOFT_DRIVERS':'null','LIBGL_ALWAYS_SOFTWARE':'1'},stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=timeout)
    (audit/(name+'.log')).write_text(result.stdout)
    results.append({'name':name,'command':argv,'returncode':result.returncode})
    (audit/'native-lifecycle-results.json').write_text(json.dumps(results,indent=2))
    print(name,result.returncode,flush=True)
    if result.returncode:
        print(result.stdout[-6000:]);raise SystemExit(result.returncode if result.returncode>0 else 1)
executables=[]
for name,source in [('original-lifecycle-probe',audit/'lifecycle_probe.cpp'),('native_nether_lifecycle',candidate/'tests/native_nether_lifecycle.cpp'),('native_nether_persistence',candidate/'tests/native_nether_persistence.cpp')]:
    obj=build/(name+'.o');exe=build/name
    compile=['nice','-n','10','c++',*shlex.split(flags['CXX_DEFINES']),*shlex.split(flags['CXX_INCLUDES']),'-std=c++14','-O0','-g','-UNDEBUG','-Wno-narrowing','-c',str(source),'-o',str(obj)]
    run(name+'-compile',compile,build)
    executables.append((name,obj,exe))
for name,obj,exe in executables:
    cmd=link.copy();cmd.insert(1,str(obj));cmd[cmd.index('-o')+1]=str(exe)
    run(name+'-link',['nice','-n','10',*cmd],build)
    if name!='native_nether_persistence':
        runtime=Path(tempfile.mkdtemp(prefix=name+'-'))
        run(name,[str(exe)],runtime)
    else:
        runtime=Path(tempfile.mkdtemp(prefix=name+'-'))
        for phase in ['write','nether','over']:
            run(name+'-'+phase,[str(exe),phase,str(runtime/'world')],runtime)
print('PASS: original unchanged failing reproduction + lifecycle + separate-process DIM-1/Overworld persistence')
