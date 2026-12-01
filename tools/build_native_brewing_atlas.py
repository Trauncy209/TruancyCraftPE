#!/usr/bin/env python3
"""Authenticated, non-destructive native atlas builder. Coordinator execution only.
Two explicit stages: --pin records local inputs for review, --build verifies them.
No image is synthesized: each changed 16x16 cell is a decoded reference crop.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
REF = Path('/home/truancy/storage-main/RecoveredProjects/4jcraft/Minecraft.Client')
# name: (item id, reference cell, native destination). Do not change registrations.
ITEMS = {
    'potion': (373, (12, 8), (12, 8)),
    'glassBottle': (374, (12, 8), (12, 8)),
    'potion_contents': (373, (13, 8), (13, 8)),
    'potion_splash': (373, (10, 9), (10, 9)),
    'brewingStand': (379, (12, 10), (12, 10)),
    'blazePowder': (377, (13, 9), (13, 7)),
    'magmaCream': (378, (13, 10), (15, 15)),
    'spiderEye': (375, (11, 8), (11, 8)),
    'fermentedSpiderEye': (376, (10, 8), (10, 8)),
    'speckledMelon': (382, (9, 8), (9, 8)),
    'carrotGolden': (396, (6, 9), (6, 8)),
    'carrots': (391, (8, 7), (8, 7)),
    'ghastTear': (370, (11, 7), (11, 7)),
    'netherStalkSeeds': (372, (13, 7), (6, 7)),
}
TERRAIN = {'brewingStand_base': ((12, 9), (12, 9)),
           'brewingStand': ((13, 9), (13, 9)),
           'netherquartz': ((15, 11), (11, 13))}
INPUTS = {
    'reference_map': REF / 'PreStitchedTextureMap.cpp',
    'reference_mesh': REF / 'TileRenderer.cpp',
    'reference_palette': REF / 'Common/res/TitleUpdate/res/colours.xml',
    'reference_items': REF / 'Common/res/1_2_2/gui/items.png',
    'reference_terrain': REF / 'Common/res/1_2_2/terrain.png',
    'reference_quartz_terrain': REF / 'Common/res/TitleUpdate/res/terrain.png',
    'base_items': ROOT / 'data/images/gui/items.png',
    'base_terrain': ROOT / 'data/images/terrain.png',
    'native_item_registration': ROOT / 'src/world/item/Item.cpp',
    'native_visual_helper': ROOT / 'src/client/renderer/NativeItemVisuals.h',
    'native_stand_helper': ROOT / 'src/client/renderer/NativeBrewingStandVisual.h',
}

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def manifest():
    return {'schema': 1, 'inputs': {k: {'path': str(v), 'sha256': digest(v)}
            for k, v in INPUTS.items()}, 'items': ITEMS, 'terrain': TERRAIN}

def cell(image, coord):
    x, y = coord
    return image.crop((x*16, y*16, x*16+16, y*16+16))

def load(key):
    image = Image.open(INPUTS[key]).convert('RGBA')
    if image.size != (256, 256):
        raise ValueError(f'{key}: expected exact 256x256, got {image.size}; no resampling allowed')
    return image

def check_map():
    text = INPUTS['reference_map'].read_text()
    for name, (_, source, _) in ITEMS.items():
        x, y = source
        pattern = rf'new SimpleIcon\(L"{name}",slotSize\*{x},slotSize\*{y},'
        if not re.search(pattern, text):
            raise ValueError(f'reference map mismatch: {name} {source}')
    for name, (source, _) in TERRAIN.items():
        x, y = source
        if not re.search(rf'new SimpleIcon\(L"{name}",slotSize\*{x},slotSize\*{y},', text):
            raise ValueError(f'reference terrain map mismatch: {name}')

def build(runtime, out):
    check_map()
    evidence = json.loads(runtime.read_text())
    if evidence.get('schema') != 1:
        raise ValueError('missing initialized runtime registry evidence')
    # Every destination must have no unrelated item user, including dynamic icons.
    # Potion and empty bottle deliberately share the glass cell only.
    for name, (owner, source, dest) in ITEMS.items():
        slot = dest[0]+16*dest[1]
        owners = [entry for entry in evidence['items'] if entry['id'] == owner]
        if len(owners) != 1:
            raise ValueError(f'missing initialized item registration {name} id {owner}')
        if name != 'potion_contents' and slot not in owners[0]['icons']:
            raise ValueError(f'candidate registration destination changed: {name} {dest}')
        allowed = {owner}
        if dest == (12, 8):
            allowed |= {373, 374}
        collisions = [entry for entry in evidence['items']
                      if slot in entry['icons'] and entry['id'] not in allowed]
        if collisions:
            raise ValueError(f'UNRELATED ITEM DESTINATION COLLISION {name} slot {slot}: {collisions}')
    stand_ids = evidence.get('brewing_stand_ids', [])
    if len(stand_ids) != 1:
        raise ValueError('expected exactly one initialized brewing stand tile')
    for entry in evidence['tiles']:
        if set(entry['icons']) & {156, 157} and entry['id'] not in stand_ids:
            raise ValueError(f'UNRESERVED TERRAIN SLOT: {entry}')
        if 219 in entry['icons'] and entry['id'] != 153:
            raise ValueError(f'UNRESERVED QUARTZ TERRAIN SLOT: {entry}')
    quartz = [entry for entry in evidence['tiles'] if entry['id'] == 153]
    if len(quartz) != 1 or 219 not in quartz[0]['icons']:
        raise ValueError('expected initialized native quartz ore at main-atlas slot 219')
    out.mkdir(parents=True, exist_ok=True)
    results = []
    for kind, mappings, target in [
        ('items', {k: (v[1], v[2]) for k, v in ITEMS.items()}, 'native-brewing-items.png'),
        ('terrain', TERRAIN, 'native-brewing-terrain.png')]:
        base, reference = load('base_'+kind), load('reference_'+kind)
        result = base.copy()
        changed = set()
        for name, (src, dst) in mappings.items():
            source = load('reference_quartz_terrain') if name == 'netherquartz' else reference
            patch = cell(source, src)
            result.paste(patch, (dst[0]*16, dst[1]*16))
            changed.add(tuple(dst))
        path = out / target
        result.save(path)
        decoded = Image.open(path).convert('RGBA')
        for name, (src, dst) in mappings.items():
            source = load('reference_quartz_terrain') if name == 'netherquartz' else reference
            assert cell(decoded, dst).tobytes() == cell(source, src).tobytes(), name
        for y in range(16):
            for x in range(16):
                if (x, y) not in changed:
                    assert cell(decoded, (x, y)).tobytes() == cell(base, (x, y)).tobytes()
        results.append({'path': str(path), 'sha256': digest(path),
                        'pixel_equality': True, 'unchanged_cells_equal': True,
                        'cells': mappings})
    # Recheck originals after all writes. The outputs are never source paths.
    return {'schema': 1, 'outputs': results, 'registry_sha256': digest(runtime),
            'inputs': manifest(), 'acceptance': 'asset verification only; no visual pass'}

def main():
    p = argparse.ArgumentParser(description=__doc__)
    g = p.add_mutually_exclusive_group(required=True)
    g.add_argument('--pin', action='store_true')
    g.add_argument('--build', action='store_true')
    p.add_argument('--lock', type=Path, required=True)
    p.add_argument('--registry', type=Path)
    p.add_argument('--out', type=Path, default=ROOT/'tools/native-brewing-generated')
    a = p.parse_args()
    current = json.loads(json.dumps(manifest()))
    if a.pin:
        if a.lock.exists():
            raise ValueError('refusing to replace existing pin; review/select a new lock path')
        check_map()
        a.lock.write_text(json.dumps(current, indent=2)+'\n')
        print(f'PIN CREATED FOR COORDINATOR REVIEW: {a.lock}; no assets built')
        return
    if current != json.loads(a.lock.read_text()):
        raise ValueError('input hash or coordinate manifest changed since pin')
    if not a.registry:
        p.error('--build requires --registry from native_potion_visual_cpu')
    # Never permit an output path to replace originals, even via symlinks.
    for filename in ('native-brewing-items.png', 'native-brewing-terrain.png'):
        if (a.out/filename).resolve() in {v.resolve() for v in INPUTS.values()}:
            raise ValueError('output aliases an input')
    report = build(a.registry, a.out)
    if current != json.loads(json.dumps(manifest())):
        raise ValueError('input modified during build')
    (a.out/'asset-verification.json').write_text(json.dumps(report, indent=2)+'\n')
    print(json.dumps(report, indent=2))

if __name__ == '__main__':
    main()
