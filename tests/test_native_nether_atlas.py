#!/usr/bin/env python3
"""Native Nether atlas regression; runs without the external reference checkout."""
from pathlib import Path
from PIL import Image
import hashlib
root=Path(__file__).resolve().parents[1]
base=Image.open(root/'data/images/terrain.png').convert('RGBA')
atlas=Image.open(root/'data/images/native-brewing-terrain.png').convert('RGBA')
assert base.size==atlas.size==(256,256)
def cell(im,x,y):return im.crop((x*16,y*16,x*16+16,y*16+16)).tobytes()
changed={(x,y) for y in range(16) for x in range(16) if cell(base,x,y)!=cell(atlas,x,y)}
# The brewing-stand base crop (12,9) already equals the native base image;
# only its upright (13,9) and the new quartz slot differ in decoded pixels.
assert changed=={(13,9),(11,13)},changed
# Decoded RGBA crop from pinned 4j TitleUpdate terrain (15,11), not the older
# 1_2_2 atlas where that cell has no quartz ore. No resampling or invented art.
assert hashlib.sha256(cell(atlas,11,13)).hexdigest()=='e2b2bf2f2ae87677dc81e8149ede4475101df0f2b425866ed9d816663ecf0b0f'
green=0
ore=atlas.crop((176,208,192,224))
for pixel in (ore.getpixel((x,y)) for y in range(16) for x in range(16)):
    assert isinstance(pixel,tuple) and len(pixel)==4
    r,g,b,_=pixel
    green+=int(g>r*1.2 and g>b*1.2 and g>45)
assert green==0
print('PASS native quartz ore crop, no green ore texels, atlas size, and all unrelated cells preserved')
