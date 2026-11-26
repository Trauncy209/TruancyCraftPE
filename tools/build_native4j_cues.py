#!/usr/bin/env python3
"""Coordinator-only builder: authenticated XSB membership, never filename groups.
No downloads. Missing WAVs require the SHA-pinned official vgmstream-cli.
Writes only derived candidate data, never reference banks or build directories.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path
import subprocess
import tempfile
import wave
from native4j_xsb_cues import Reader, parse

ROOT = Path(__file__).resolve().parents[1]
EVIDENCE = ROOT.parent / 'parity-finish/audio-build/verified-xsb-cues.json'
DECODER_SHA = 'e736da315053bf91796d01eca18b54cbcc2d5b328eecdaf15786e7838251f581'
XSB_SHA = '97bd763789059c94148d90b21eb9841faaf7ec3352074614885093544235e2d8'

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def volbyte(value):
    # Pinned FAudio FACT_internal.c read_volbyte and CalculateAmplitudeRatio.
    return 0.0 if value == 0 else 10 ** ((3969 * math.log10(value / 28240) + 8715) / 2000)

def xgs(path):
    """Bounded FAudio ParseAudioEngine layout, including actual RPC bindings."""
    data = path.read_bytes()
    assert data[:4] in (b'XGSF', b'FSGX'), 'XGS magic'
    r = Reader(data, '<' if data[:4] == b'XGSF' else '>', 4)
    version, tool = r.get('H'), r.get('H')
    r.get('H'); r.get('Q'); platform = r.get('B')
    assert platform in (3, 7)
    counts = [r.get('H') for _ in range(7)]
    offsets = [r.get('I') for _ in range(11)]
    nc, nv, _, _, nr, _, _ = counts
    assert 0 < nc < 256 and 0 < nv < 256 and nr < 1024
    names = [r.text(r.at(offsets[5] + 6*i).get('I')) for i in range(nv)]
    q = r.at(offsets[1]); variables = []
    for name in names:
        variables.append(dict(name=name, access=q.get('B'), initial=q.get('f'), minimum=q.get('f'), maximum=q.get('f')))
    q = r.at(offsets[0]); categories = []
    for _ in range(nc):
        limit, fadein, fadeout, behavior, parent, volume, visibility = q.get('B'), q.get('H'), q.get('H'), q.get('B'), q.get('H'), q.get('B'), q.get('B')
        categories.append(dict(parent=parent, volume_byte=volume, gain=volbyte(volume)))
    q = r.at(offsets[8]); rpcs = {}
    for _ in range(nr):
        code = q.p
        variable, count, parameter = q.get('H'), q.get('B'), q.get('H')
        assert variable < nv and 0 < count < 256
        points = [dict(x=q.get('f'), y=q.get('f'), type=q.get('B')) for _ in range(count)]
        assert all(math.isfinite(p['x']) and math.isfinite(p['y']) for p in points)
        assert all(a['x'] < b['x'] for a,b in zip(points,points[1:]))
        rpcs[code] = dict(variable=variables[variable], parameter=parameter, points=points)
    return dict(source=str(path), sha256=digest(path), version=version, tool_version=tool,
                variables=variables, categories=categories, rpcs=rpcs)

def category_gain(settings, index):
    gain, seen = 1., set()
    while index != 65535:
        assert 0 <= index < len(settings['categories']) and index not in seen
        seen.add(index); c = settings['categories'][index]
        gain *= c['gain']; index = c['parent']
    return gain

def derive(cue, settings):
    assert len(cue['events']) == 1, 'multi-event cue not implemented'
    event = cue['events'][0]
    assert event['type'] in (2, 3) and event['loop_count'] == 0 and event['timestamp'] == 0
    assert not event.get('effects') and not event.get('random_offset', 0)
    assert event['variation_type'] in (None, 3)
    for w in event['waves']:
        assert w['bank'] == 'resident' and 0 <= w['index'] < 65536
        assert 0 <= w['weight_min'] < w['weight_max'] <= 255
        assert w['weight'] == w['weight_max'] - w['weight_min']
    rpcs = [settings['rpcs'][code] for code in cue['rpc_codes']]
    # Do not assume RPC code211 means Pitch. Resolve its actual XGS variable
    # and parameter; fail on any unrelated/unsupported RPC instead of faking it.
    assert len(rpcs) <= 1
    curve, minimum, maximum = '-', 0., 0.
    if rpcs:
        rpc = rpcs[0]
        assert rpc['parameter'] == 1 and rpc['variable']['name'] == 'Pitch', rpc
        assert all(p['type'] == 0 for p in rpc['points']), 'nonlinear pitch RPC'
        minimum, maximum = rpc['variable']['minimum'], rpc['variable']['maximum']
        curve = ','.join(f"{p['x']:.9g}:{p['y']:.9g}" for p in rpc['points'])
    gain = volbyte(cue['volume_byte']) * category_gain(settings, cue['category'])
    if 'track_volume_byte' in event:
        gain *= volbyte(event['track_volume_byte'])
    return dict(name=cue['name'], gain=gain, cents=cue['pitch'], pitch_min=minimum, pitch_max=maximum,
                curve=curve, variation=event['variation_type'] or 0,
                waves=[dict(id=f"native4j.sample.resident.{w['index']+1}", **w) for w in event['waves']],
                pitch_rpc=bool(rpcs))

def row(binding):
    b = binding
    return '\t'.join([b['name'], format(b['gain'], '.9g'), str(b['cents']), str(b['pitch_min']), str(b['pitch_max']), b['curve'], str(b['variation']),
                      ','.join(f"{w['id']}:{w['weight']}" for w in b['waves'])])

def pcm_info(path):
    with wave.open(str(path), 'rb') as f:
        assert f.getcomptype() == 'NONE' and f.getsampwidth() == 2 and f.getnchannels() in (1, 2)
        frames, rate, channels = f.getnframes(), f.getframerate(), f.getnchannels()
        assert frames > 0 and 8000 <= rate <= 192000
        pcm = f.readframes(frames)
        assert len(pcm) == frames * channels * 2
        return dict(channels=channels, sample_width=2, sample_rate=rate, frames=frames,
                    pcm_sha256=hashlib.sha256(pcm).hexdigest(), wav_sha256=digest(path))

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--evidence', type=Path, default=EVIDENCE)
    p.add_argument('--reference', type=Path, default=Path('/home/truancy/storage-main/RecoveredProjects/4jcraft'))
    p.add_argument('--decoder', type=Path, default=ROOT.parent/'parity-finish/audio-tools/vgmstream-cli')
    p.add_argument('--decode-missing', action='store_true')
    a = p.parse_args()
    evidence = json.loads(a.evidence.read_text())
    bank = evidence['soundbank']
    assert bank['sha256'] == XSB_SHA and bank['selected_cue_count'] == 26 and bank['cue_count'] == 138
    assert digest(Path(bank['source'])) == bank['sha256']
    assert parse(Path(bank['source'])) == bank, 'verified evidence differs from independent reparse'
    assert digest(Path(evidence['routing_source'])) == evidence['routing_sha256']
    settings = xgs(a.reference/'Minecraft.Client/Common/res/TitleUpdate/audio/Minecraft.xgs')
    bindings = [derive(c, settings) for c in bank['cues']]
    assert len(set(b['name'] for b in bindings)) == 26
    data = ROOT/'data/sounds/native4j'
    original = json.loads((data/'resident-provenance.json').read_text())
    source = Path(original['source'])
    assert digest(source) == original['source_sha256']
    assert original['decoder_sha256'] == DECODER_SHA
    samples = {s['subsong']:dict(s) for s in original['samples']}
    extra = data/'cue-added-samples.json'
    if extra.exists():
        for sample in json.loads(extra.read_text()):
            assert sample['subsong'] not in samples
            samples[sample['subsong']] = sample
    # Verify every original sample, including unused raw IDs, before changing its index.
    for sample in samples.values():
        assert Path(sample['file']).name == sample['file']
        info = pcm_info(data/sample['file'])
        assert info['wav_sha256'] == sample['wav_sha256'] and info['pcm_sha256'] == sample['pcm_sha256']
    required = sorted({w['index']+1 for b in bindings for w in b['waves']})
    missing = [i for i in required if i not in samples]
    if missing:
        assert a.decode_missing, f'Missing one-based resident stream indices {missing}; rerun with --decode-missing'
        assert digest(a.decoder) == DECODER_SHA, 'official decoder pin mismatch'
        # Private temporary output; no shared build tree or reference mutation.
        with tempfile.TemporaryDirectory(prefix='native4j-waves-') as tmp:
            decoded = []
            for stream in missing:
                target = Path(tmp)/f'resident_{stream}_verified.wav'
                subprocess.run([str(a.decoder), '-s', str(stream), '-o', str(target), str(source)], check=True)
                sample = dict(file=target.name, subsong=stream, name='XSB-index-bound', **pcm_info(target))
                decoded.append((target, sample))
            # Only publish real successfully decoded data after the complete batch succeeds.
            for target, sample in decoded:
                (data/sample['file']).write_bytes(target.read_bytes()); samples[sample['subsong']] = sample
    additions = [samples[i] for i in sorted(samples) if i not in {s['subsong'] for s in original['samples']}]
    extra.write_text(json.dumps(additions, indent=2)+'\n')
    # Preserve the original 55-sample inventory and its already-passing loader
    # test unchanged. New cue-required streams use a separate additive index.
    lines = []
    for s in additions:
        i=s['subsong']
        lines.append(f"native4j.sample.resident.{i} sounds/native4j/{s['file']} sounds/java/{s['wav_sha256'][:24]}.wav")
    (data/'cue-samples.tsv').write_text(('\n'.join(lines)+'\n') if lines else '')
    (data/'cues.tsv').write_text('native4j-cues-v1\n'+'\n'.join(row(b) for b in bindings)+'\n')
    provenance = dict(method='verified title-update XSB membership; bounded XGS RPC/category parse; one-based decode = zero-based wave+1',
                      evidence_sha256=digest(a.evidence), verified_xsb=evidence, xgs=settings,
                      decoder_sha256=DECODER_SHA, source_wavebank_sha256=digest(source), bindings=bindings,
                      samples=[samples[i] for i in required], all_raw_weights_255=all(w['weight']==255 for b in bindings for w in b['waves']),
                      selection='FAudio type3: new cue weighted seed, then weighted draw excluding seed; no cross-play history',
                      attenuation='Xbox linear (0,1),(1,0); scaler30 Ghast,16 default; event eligibility80 is separate',
                      android='SoundPool final gain clamps [0,1] AFTER linear attenuation; cannot reproduce Xbox output matrix or >1 transport gain',
                      event1009='No client handler in pinned LevelRenderer.cpp; intentionally not invented')
    (data/'cue-provenance.json').write_text(json.dumps(provenance, indent=2)+'\n')
    print('BUILT', len(bindings), 'verified cue bindings;', len(required), 'required WAVs;', len(missing), 'new decodes')

if __name__ == '__main__':
    main()
