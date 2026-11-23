#!/usr/bin/env python3
"""Build assertion probes against the actual isolated client's object/link inputs."""
from pathlib import Path
import json,shlex,subprocess,os,sys
root=Path(__file__).resolve().parents[1]
build=root.parent/'build-render'
commands=json.loads((build/'compile_commands.json').read_text())
main=next(row for row in commands if row['file']==str(root/'src/main.cpp'))
flags=shlex.split(main['command'])
# Same client compile flags; change only the entry translation unit/output.
link=shlex.split((build/'CMakeFiles/MinecraftPE.dir/link.txt').read_text())
mainobj='CMakeFiles/MinecraftPE.dir/src/main.cpp.o'
assert mainobj in link
for stem in ['native_nether_render_smoke','native_nether_render_audio']:
    obj=build/(stem+'.o');binary=build/stem
    compilecmd=flags.copy();compilecmd[compilecmd.index('-o')+1]=str(obj);compilecmd[compilecmd.index('-c')+1]=str(root/'tests'/(stem+'.cpp'))
    linkcmd=link.copy();linkcmd[linkcmd.index(mainobj)]=str(obj);linkcmd[linkcmd.index('-o')+1]=str(binary)
    print(shlex.join(compilecmd),flush=True);subprocess.run(['nice','-n','10']+compilecmd,cwd=build,check=True)
    if '--compile-only' not in sys.argv:
        print('Linking',stem,'against production client objects',flush=True);subprocess.run(['nice','-n','10']+linkcmd,cwd=build,check=True)
if '--compile-only' in sys.argv:
    print('PASS probe compilation only (not linked or executed)',flush=True)
    sys.exit(0)
scenes=root.parent/'render-scenes';scenes.mkdir(exist_ok=True)
env=os.environ.copy();env['LIBGL_ALWAYS_SOFTWARE']='1';env['ALSOFT_DRIVERS']='null'
subprocess.run(['xvfb-run','-a','-s','-screen 0 800x600x24',str(build/'native_nether_render_smoke'),str(scenes)],cwd=root,env=env,check=True)
subprocess.run([str(build/'native_nether_render_audio')],cwd=root,env=env,check=True)
print('PASS production-linked native Nether render and audio probes',flush=True)
