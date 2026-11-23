#!/usr/bin/env python3
"""Link assertion-based tests against current production dedicated objects."""
from pathlib import Path
import os, re, shlex, subprocess, sys, json, tempfile, time
root=Path(__file__).resolve().parents[1]
base=root.parent
build=Path(os.environ.get('TCPE_NETHER_TEST_BUILD',str(base/'build-generation'))).resolve()
evidence=Path(os.environ.get('TCPE_NETHER_TEST_EVIDENCE',str(base/'generation-test-evidence'))).resolve()
evidence.mkdir(parents=True,exist_ok=True)

def memory_guard():
    values={s.split(':')[0]:int(s.split()[1])*1024 for s in Path('/proc/meminfo').read_text().splitlines()}
    if values['MemAvailable']<7*1024**3:
        raise RuntimeError('RAM guard: need >=7 GiB available before starting tests (preserve >=6 GiB)')

def run(cmd,log,env=None,timeout=300):
    memory_guard()
    start=time.monotonic()
    p=subprocess.run(['nice','-n','10']+list(map(str,cmd)),cwd=build,env=env,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=timeout)
    (evidence/log).write_text(p.stdout)
    print(f'{log}: exit={p.returncode} seconds={time.monotonic()-start:.1f}',flush=True)
    if p.returncode:
        print(p.stdout[-6000:],flush=True)
        raise RuntimeError(f'{log}: command failed ({p.returncode})')
    return p.stdout

if '--link' in sys.argv:
    args=shlex.split((build/'CMakeFiles/tcpe-server.dir/link.txt').read_text())
    objects=[build/a for a in args if a.endswith('.o') and 'main_dedicated.cpp.o' not in a]
    for name in ('native_nether_generation','native_nether_fortress','native_nether_generation_bounds'):
        run(['c++','-std=gnu++14','-DSTANDALONE_SERVER','-Wno-narrowing','-ffunction-sections','-fdata-sections','-I'+str(root/'src'),'-I'+str(root/'glad/include'),'-I'+str(root/'include'),root/'tests'/(name+'.cpp'),*objects,'-Wl,--gc-sections','-lz','-pthread','-o',build/name],name+'-link.log')

results=[]
if '--bounds' in sys.argv:
    failures=[]
    for infinite in (0,1):
        try:
            run([build/'native_nether_generation_bounds',infinite],f'bounds-infinite{infinite}.log')
        except RuntimeError as error:
            failures.append(str(error))
    if failures:
        raise RuntimeError('Production cache acceptance failed: '+'; '.join(failures))

if '--smoke' in sys.argv:
    for name,args in [('native_nether_generation',['123456789','0','0']),('native_nether_fortress',['123456789','0','check','unused'])]:
        run([build/name,*args],name+'-smoke.log')

if '--matrix' in sys.argv:
    for seed in (0,123456789,-941328):
        expected={}
        for order,perturb,fill in ((0,0,0),(1,85,85),(2,170,170)):
            env=dict(os.environ,MALLOC_PERTURB_=str(perturb))
            for name,args in [('terrain',[seed,order,fill]),('fortress',[seed,order,'check','unused'])]:
                exe=build/('native_nether_generation' if name=='terrain' else 'native_nether_fortress')
                output=run([exe,*args],f'{name}-{seed}-order{order}-perturb{perturb}.log',env=env)
                matches=re.findall(r'^HASH '+name+r' seed=-?\d+ ([0-9a-f]{16})$',output,re.M)
                if len(matches)!=1:raise AssertionError(f'missing unique {name} hash')
                digest=matches[0]
                if name in expected and digest!=expected[name]:raise AssertionError(f'{name} determinism failed seed={seed}: {digest} != {expected[name]}')
                expected[name]=digest
                results.append(dict(name=name,seed=seed,order=order,malloc_perturb=perturb,preconstruction_fill=fill,hash=digest))
        print(f'PASS deterministic subprocess comparisons seed={seed}: {expected}',flush=True)
    # Independent write/read processes with different allocator patterns.
    save=Path(tempfile.mkdtemp(prefix='nether-fortress-',dir=evidence))
    run([build/'native_nether_fortress',123456789,0,'write',save],'disk-write.log',env=dict(os.environ,MALLOC_PERTURB_='85'))
    run([build/'native_nether_fortress',123456789,2,'read',save],'disk-read.log',env=dict(os.environ,MALLOC_PERTURB_='170'))
    (evidence/'results.json').write_text(json.dumps(dict(determinism=results,production_save_reload=True),indent=2)+'\n')
    print('PASS native Nether matrix and independent disk save/reload',flush=True)
