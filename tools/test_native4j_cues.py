#!/usr/bin/env python3
"""Run AFTER build_native4j_cues.py. No services/build trees touched.
Real OpenAL null driver readback is mandatory by default, not an optional skip.
"""
import argparse
import copy
import json
import os
from pathlib import Path
import subprocess
import tempfile
from build_native4j_cues import ROOT, EVIDENCE, digest, xgs, derive, row, pcm_info
from native4j_xsb_cues import parse

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--cxx',default='c++')
    p.add_argument('--cpu-only',action='store_true',help='Explicit partial run; NOT backend verification')
    a=p.parse_args()
    data=ROOT/'data/sounds/native4j'
    evidence=json.loads(EVIDENCE.read_text()); bank=evidence['soundbank']
    doc=json.loads((data/'cue-provenance.json').read_text())
    assert doc['evidence_sha256']==digest(EVIDENCE)
    assert doc['verified_xsb']==evidence
    assert parse(Path(bank['source']))==bank
    settings=xgs(Path(doc['xgs']['source']))
    # JSON integer RPC keys become strings when serialized; compare normalized.
    assert json.loads(json.dumps(settings))==doc['xgs']
    bindings=[derive(c,settings) for c in bank['cues']]
    assert bindings==doc['bindings']
    assert (data/'cues.tsv').read_text()=='native4j-cues-v1\n'+'\n'.join(row(b) for b in bindings)+'\n'
    raw=list(w for c in bank['cues'] for e in c['events'] for w in e['waves'])
    assert doc['all_raw_weights_255']==all(w['weight']==255 for w in raw)
    index={}
    manifest_text=(data/'resident-samples.tsv').read_text()+(data/'cue-samples.tsv').read_text()
    for line in manifest_text.splitlines():
        ident,path,android=line.split();assert ident not in index
        assert path.startswith('sounds/native4j/') and '..' not in path
        index[ident]=(path,android)
    samples={s['subsong']:s for s in doc['samples']}
    for cue,binding in zip(bank['cues'],bindings):
        assert cue['name']==binding['name']
        for source,bound in zip(cue['events'][0]['waves'],binding['waves']):
            # Strict zero-/one-based bridge: would catch every off-by-one shift.
            stream=source['index']+1
            assert bound['id']==f'native4j.sample.{source["bank"]}.{stream}'
            assert all(bound[key]==source[key] for key in source)
            sample=samples[stream];info=pcm_info(data/sample['file'])
            assert all(info[k]==sample[k] for k in info)
            path,android=index[bound['id']]
            assert path==f'sounds/native4j/{sample["file"]}'
            assert android==f'sounds/java/{str(info["wav_sha256"])[:24]}.wav'
    # Unsupported inputs MUST fail, not synthesize or infer memberships.
    bad=copy.deepcopy(bank['cues'][0]);bad['events'][0]['waves'][0]['weight']=1
    try: derive(bad,settings)
    except AssertionError: pass
    else: raise AssertionError('corrupt decoded weight accepted')
    bad=copy.deepcopy(bank['cues'][0]);bad['events'][0]['waves'][0]['bank']='invented'
    try: derive(bad,settings)
    except AssertionError: pass
    else: raise AssertionError('unknown bank accepted')
    # Scope contracts supplement (not replace) runtime/backend checks.
    engine=(ROOT/'src/client/sound/SoundEngine.cpp').read_text()
    native=engine.split('bool SoundEngine::playNativeCue(',1)[1].split('\n#if defined(PRE_ANDROID23)\nvoid SoundEngine::play(',1)[0]
    assert 'mc->level->isJavaServerLevel()' in native
    assert '_getVolumeMult(' not in native and 'Mth::clamp(' not in native
    assert 'return true; // fail closed' in native and 'cue->gain' in native
    renderer=(ROOT/'src/client/renderer/LevelRenderer.cpp').read_text().split('void LevelRenderer::levelEvent(',1)[1]
    assert 'type==1007 || type==1008' in renderer and 'level->isJavaServerLevel()' in renderer
    assert '80.f*80.f' in renderer and '(first-second)*0.2f+1.f' in renderer
    assert 'x+.5f,py=y+.5f,pz=z+.5f' in renderer and 'px,py,pz,2.f,pitch' in renderer
    assert 'case 1009' not in renderer
    with tempfile.TemporaryDirectory(prefix='native4j-tests-') as tmp:
        tmp=Path(tmp)
        subprocess.run([a.cxx,'-std=c++14','-O2','-UNDEBUG',str(ROOT/'tests/native4j_cue_bank.cpp'),'-o',str(tmp/'selector')],check=True)
        subprocess.run([str(tmp/'selector'),str(data/'cues.tsv')],check=True)
        if not a.cpu_only:
            command=[a.cxx,'-std=c++14','-O2','-UNDEBUG','-DPLATFORM_DESKTOP','-ffunction-sections','-fdata-sections','-I'+str(ROOT/'src'),
                     str(ROOT/'tests/native4j_backend.cpp'),str(ROOT/'src/platform/audio/SoundSystemAL.cpp'),
                     str(ROOT/'src/util/Mth.cpp'),str(ROOT/'src/platform/time.cpp'),'-Wl,--gc-sections','-lopenal','-o',str(tmp/'backend')]
            subprocess.run(command,check=True)
            env=dict(os.environ,ALSOFT_DRIVERS='null')
            subprocess.run([str(tmp/'backend'),str(data/samples[34]['file'])],env=env,check=True)
            subprocess.run([a.cxx,'-std=c++14','-O2','-UNDEBUG','-DPLATFORM_DESKTOP','-ffunction-sections','-fdata-sections','-I'+str(ROOT/'src'), '-I'+str(ROOT/'include'),
                    str(ROOT/'tests/native4j_cue_samples.cpp'),str(ROOT/'src/client/sound/JavaSoundBank.cpp'),str(ROOT/'src/util/Mth.cpp'),str(ROOT/'src/platform/time.cpp'),
                            '-Wl,--gc-sections','-lopenal','-o',str(tmp/'samples')],check=True)
            subprocess.run([str(tmp/'samples'),str(ROOT/'data')],env=env,check=True)
    print('PASS exact XSB/XGS provenance, every required real WAV, index/weight matching, source contracts, CPU selector'+(' (PARTIAL: backend not run)' if a.cpu_only else ', real OpenAL null backend'))

if __name__=='__main__':main()
