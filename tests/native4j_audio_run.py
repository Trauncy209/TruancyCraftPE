#!/usr/bin/env python3
"""Private serial audio compile + functional WAV/OpenAL test; no shared writes."""
import json,pathlib,shlex,subprocess,os
root=pathlib.Path(__file__).resolve().parents[1]
out=root.parent/'parity-finish/audio-build';out.mkdir(parents=True,exist_ok=True)
commands=json.loads((root.parent/'build-render/compile_commands.json').read_text())
base=None
cwd=root
for suffix in ['client/sound/SoundEngine.cpp','world/entity/monster/Blaze.cpp','world/entity/monster/Ghast.cpp','world/entity/monster/Slime.cpp']:
    mem=int(next(l.split()[1] for l in pathlib.Path('/proc/meminfo').read_text().splitlines() if l.startswith('MemAvailable:')))
    assert mem>=7*1024*1024,'Need >=7GiB available'
    row=next(r for r in commands if r['file'].endswith('/'+suffix))
    cmd=shlex.split(row['command']);obj=out/(pathlib.Path(suffix).stem+'.o');cmd[cmd.index('-o')+1]=str(obj)
    result=subprocess.run(cmd,cwd=row['directory'],text=True,capture_output=True)
    (out/(obj.stem+'.log')).write_text(result.stdout+result.stderr)
    assert result.returncode==0,result.stderr
    print('PASS fresh compile',suffix)
    if base is None:
        base=cmd[:]; i=base.index('-o');del base[i:i+2]; i=base.index('-c');del base[i:i+2]
        cwd=row['directory']
assert base is not None
base+=['-UNDEBUG']
result=subprocess.run(base+['-DPRE_ANDROID23','-c',str(root/'src/client/sound/SoundEngine.cpp'),'-o',str(out/'SoundEngine-android-branch.o')],cwd=cwd,text=True,capture_output=True)
(out/'SoundEngine-android-branch.log').write_text(result.stdout+result.stderr);assert result.returncode==0,result.stderr
print('PASS PRE_ANDROID23 SoundEngine host compile (not Android NDK/device verification)')
for file in ['tests/native4j_audio_load.cpp','src/client/sound/JavaSoundBank.cpp']:
    obj=out/(pathlib.Path(file).stem+'.o')
    result=subprocess.run(base+['-ffunction-sections','-fdata-sections','-c',str(root/file),'-o',str(obj)],cwd=cwd,text=True,capture_output=True)
    (out/(obj.stem+'.log')).write_text(result.stdout+result.stderr);assert result.returncode==0,result.stderr
exe=out/'native4j_audio_load'
cmd=['c++',str(out/'native4j_audio_load.o'),str(out/'JavaSoundBank.o'),'-Wl,--gc-sections','-lopenal','-o',str(exe)]
r=subprocess.run(cmd,text=True,capture_output=True);(out/'link.log').write_text(r.stdout+r.stderr);assert r.returncode==0,r.stderr
r=subprocess.run([str(exe)],cwd=root,env=dict(os.environ,ALSOFT_DRIVERS='null'),text=True,capture_output=True)
(out/'run.log').write_text(r.stdout+r.stderr);print(r.stdout+r.stderr);assert r.returncode==0,r.returncode
