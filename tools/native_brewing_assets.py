#!/usr/bin/env python3
"""Milk extension of the existing pinned native atlas builder; Java inputs read-only.
Coordinator only. --install requires a verified --build and writes ONLY the native
item atlas, rejecting any differences outside the milk cell in an existing atlas.
"""
import argparse
import json
from pathlib import Path
import build_native_brewing_atlas as builder
from PIL import Image

builder.ITEMS['milk'] = (335, (13, 4), (13, 4))
builder.INPUTS['milk_asset_helper'] = Path(__file__).resolve()
builder.INPUTS['milk_item_header'] = builder.ROOT / 'src/world/item/alchemy/NativeMilkBucketItem.h'

def main():
    p = argparse.ArgumentParser(description=__doc__)
    mode = p.add_mutually_exclusive_group(required=True)
    mode.add_argument('--pin', action='store_true')
    mode.add_argument('--build', action='store_true')
    p.add_argument('--install', action='store_true')
    p.add_argument('--lock', required=True, type=Path)
    p.add_argument('--registry', type=Path)
    p.add_argument('--out', type=Path, default=builder.ROOT/'tools/native-brewing-milk-generated')
    a = p.parse_args()
    current = json.loads(json.dumps(builder.manifest()))
    builder.check_map()  # includes the pinned SimpleIcon milk binding (13,4).
    if a.pin:
        if a.install:
            p.error('--install requires --build')
        if a.lock.exists():
            raise ValueError('refusing to replace existing lock')
        a.lock.write_text(json.dumps(current, indent=2)+'\n')
        return
    if not a.registry:
        p.error('--build requires initialized runtime --registry')
    if current != json.loads(a.lock.read_text()):
        raise ValueError('pin changed; review new lock, do not bypass')
    originals = {v.resolve() for v in builder.INPUTS.values()}
    for name in ('native-brewing-items.png', 'native-brewing-terrain.png', 'asset-verification.json'):
        if (a.out/name).resolve() in originals:
            raise ValueError('output aliases input')
    target = builder.ROOT/'data/images/gui/native-brewing-items.png'
    if a.install and (a.out/'native-brewing-items.png').resolve() == target.resolve():
        raise ValueError('stage separately before install')
    report = builder.build(a.registry, a.out)
    if current != json.loads(json.dumps(builder.manifest())):
        raise ValueError('inputs changed while building')
    if a.install:
        if target.is_symlink():
            raise ValueError('refusing symlink install target')
        staged = a.out/'native-brewing-items.png'
        if target.exists():
            old = Image.open(target).convert('RGBA')
            new = Image.open(staged).convert('RGBA')
            if old.size != new.size:
                raise ValueError('existing native atlas size differs')
            for y in range(16):
                for x in range(16):
                    if (x,y) != (13,4) and builder.cell(old,(x,y)).tobytes() != builder.cell(new,(x,y)).tobytes():
                        raise ValueError(f'refusing unrelated native atlas overwrite at {(x,y)}')
        # Atomic same-directory replacement; never touches items.png or terrain.
        temporary = target.with_name(target.name+'.milk.tmp')
        with temporary.open('xb') as stream:
            stream.write(staged.read_bytes())
        temporary.replace(target)
        if target.read_bytes() != staged.read_bytes():
            raise ValueError('installed atlas readback mismatch')
        report['installed_item_atlas'] = str(target)
    (a.out/'asset-verification.json').write_text(json.dumps(report, indent=2)+'\n')
    print(json.dumps(report, indent=2))

if __name__ == '__main__':
    main()
