#!/usr/bin/env python3
"""Reproducible intake from the owner's already-local asset archive; no network."""
import io, zipfile
from pathlib import Path
from PIL import Image
root=Path(__file__).resolve().parents[1]
archive=root.parent.parent/'tcpe-nether-q6-fresh-1793504272/tcpe/nether-assets-1.21.4.zip'
z=zipfile.ZipFile(archive)
base='1.21.4 assets/assets/minecraft/textures/'
for source,dest in [('entity/ghast/ghast.png','ghast.png'),('entity/ghast/ghast_shooting.png','ghast_shooting.png'),('entity/slime/magmacube.png','lava_slime.png'),('item/fire_charge.png','fireball.png')]:
    (root/'data/images/mob'/dest).write_bytes(z.read(base+source))
image=Image.open(io.BytesIO(z.read(base+'block/nether_portal.png'))).convert('RGBA')
assert image.width==16 and image.height%16==0
raw=image.tobytes()
# Keep canonical RGB; native chunk layer requires explicit translucent alpha.
raw=bytes(180 if i%4==3 else b for i,b in enumerate(raw))
out=root/'src/client/renderer/ptexture/PortalFrames.h'
out.write_text('// Owner-local nether-assets-1.21.4.zip: block/nether_portal.png; alpha 180.\n#pragma once\nstatic const unsigned char portalFrames[] = {\n'+''.join(','.join(map(str,raw[i:i+32]))+',\n' for i in range(0,len(raw),32))+'};\n')
print('portal frames',image.height//16,'bytes',len(raw))
