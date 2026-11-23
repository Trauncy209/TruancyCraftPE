#!/usr/bin/env python3
"""Verify candidate APK bytes, ABI, platform dependencies, assets, signing/alignment."""
import argparse, hashlib, json, re, subprocess, tempfile, zipfile
from pathlib import Path
p=argparse.ArgumentParser(); p.add_argument('--tools',type=Path,default=Path('/home/truancy/Android/Sdk/build-tools/34.0.0')); p.add_argument('apk',type=Path); p.add_argument('--abi',required=True); p.add_argument('--libs',type=Path,required=True); p.add_argument('--output',type=Path,required=True)
a=p.parse_args(); root=Path(__file__).resolve().parents[1]
ndk=Path('/home/truancy/android-ndk-r26d/toolchains/llvm/prebuilt/linux-x86_64/bin')
tools=a.tools
def run(*args): return subprocess.check_output([str(x) for x in args],text=True,stderr=subprocess.STDOUT)
def sha(b): return hashlib.sha256(b).hexdigest()
system={'libc.so','libm.so','libdl.so','liblog.so','libandroid.so','libEGL.so','libGLESv3.so','libGLESv1_CM.so','libOpenSLES.so','libz.so'}
report={'apk':str(a.apk.resolve()),'apk_sha256':sha(a.apk.read_bytes()),'abi':a.abi,'libraries':{},'assets':{}}
with zipfile.ZipFile(a.apk) as z:
    names=z.namelist(); assert len(names)==len(set(names)), 'duplicate ZIP entries'
    packaged={Path(n).name for n in names if n.startswith('lib/') and n.endswith('.so')}
    assert {'libminecraftpe.so','libtcpe_java_network.so'}<=packaged
    assert all(n.startswith(f'lib/{a.abi}/') for n in names if n.startswith('lib/') and n.endswith('.so'))
    with tempfile.TemporaryDirectory() as tmp:
        for name in sorted(packaged):
            payload=z.read(f'lib/{a.abi}/{name}'); source=a.libs/a.abi/name
            assert source.read_bytes()==payload, f'Native bytes differ: {name}'
            path=Path(tmp)/name; path.write_bytes(payload)
            header=run(ndk/'llvm-readelf','-h',path)
            expected={'x86_64':'Advanced Micro Devices X86-64','arm64-v8a':'AArch64','armeabi-v7a':'ARM'}[a.abi]
            assert expected in header, header
            dynamic=run(ndk/'llvm-readelf','-d',path)
            needed=re.findall(r'\(NEEDED\).*?\[(.*?)\]',dynamic)
            assert not(set(needed)-system-packaged), (name,needed)
            symbols=run(ndk/'llvm-readelf','--dyn-syms','--wide',path)
            if name=='libminecraftpe.so':
                assert 'Java_com_mojang_minecraftpe_MainActivity_nativeOnCreate' in symbols
                assert 'libtcpe_java_network.so' in needed
                assert 'libGLESv3.so' in needed
            report['libraries'][name]={'sha256':sha(payload),'needed':needed,'elf_header':header,'program_headers':run(ndk/'llvm-readelf','-l',path)}
    for source in sorted((root/'data/images').rglob('*')):
        if source.is_file():
            name='assets/'+source.relative_to(root/'data/images').as_posix()
            data=z.read(name); assert data==source.read_bytes(),name
            report['assets'][name]=sha(data)
    for folder in ('sound','sounds/java'):
        for source in sorted((root/'data'/folder).rglob('*')):
            if source.is_file():
                name='assets/'+folder+'/'+source.relative_to(root/'data'/folder).as_posix()
                data=z.read(name); assert data==source.read_bytes(),name
                report['assets'][name]=sha(data)
    assert z.read('classes.dex').startswith(b'dex\n')
report['signature']=run(tools/'apksigner','verify','--verbose','--print-certs',a.apk)
assert 'CN=TCPE Local Development' in report['signature'], 'Not expected development signer'
report['alignment']=run(tools/'zipalign','-c','-v','-P','16','4',a.apk)
report['badging']=run(tools/'aapt','dump','badging',a.apk)
assert re.search(r"(?:uses-gl-es:\s*|glEsVersion=)'0x30000'",report['badging']),report['badging']
a.output.write_text(json.dumps(report,indent=2)+'\n')
print('PASS',a.abi,'native dependencies, exact candidate image/audio/library bytes, signature and alignment;',len(report['assets']),'assets; report',a.output)
