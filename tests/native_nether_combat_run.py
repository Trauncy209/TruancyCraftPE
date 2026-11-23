#!/usr/bin/env python3
"""Link probes against actual isolated dedicated engine objects (no engine mocks)."""
from pathlib import Path
import subprocess
import sys

def checked(command):
    result=subprocess.run(command)
    if result.returncode:
        print('FAILED exit',result.returncode,flush=True)
        sys.exit(1)
root=Path(__file__).resolve().parents[1]
build=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else root.parent/'build-combat'
objects=sorted((build/'CMakeFiles/tcpe-server.dir').rglob('*.cpp.o'))
objects=[p for p in objects if p.name!='main_dedicated.cpp.o']
for name in ['native_nether_combat','native_nether_entity_persistence']:
    source=root/'tests'/f'{name}.cpp'
    if not source.exists(): continue
    command=['nice','-n','10','c++','-std=c++14','-g','-DSTANDALONE_SERVER','-Wno-narrowing','-ffunction-sections','-fdata-sections','-I'+str(root/'src'),'-I'+str(root/'glad/include'),str(source),*[str(p) for p in objects],'-Wl,--gc-sections','-lz','-pthread','-o',str(build/name)]
    checked(command)
    if name=='native_nether_entity_persistence':
        checked([str(build/name),'write',str(build)])
        checked([str(build/name),'read',str(build)])
    else:
        checked([str(build/name)])
