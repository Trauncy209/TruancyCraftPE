"""Reference assets fixture/import. Never overwrite modern Java assets.
Run from candidate: python tests/native_nether_presentation_assets.py [--install]
Pinned reference Common/res/1_2_2 Nether resource pack.
"""
from pathlib import Path
from PIL import Image
import argparse, hashlib, json, shutil
p=argparse.ArgumentParser();p.add_argument('--install',action='store_true');a=p.parse_args()
root=Path(__file__).resolve().parents[1]
ref=Path('/home/truancy/storage-main/RecoveredProjects/4jcraft/Minecraft.Client/Common/res/1_2_2')
rows=[]
for src,dst in [('fire.png','blaze.png'),('ghast.png','ghast.png'),('ghast_fire.png','ghast_shooting.png'),('lava.png','lava_slime.png'),('pigzombie.png','pigzombie.png')]:
    source=ref/'mob'/src; target=root/'data/images/mob/nether_4j'/dst
    if a.install:
        target.parent.mkdir(parents=True,exist_ok=True)
        if target.exists():
            assert target.read_bytes()==source.read_bytes(), 'Refuse to replace existing different asset'
        else: shutil.copyfile(source,target)
    r=Image.open(source).convert('RGBA'); c=Image.open(target).convert('RGBA')
    assert r.size==c.size==(64,32), (src,r.size,c.size)
    assert r.tobytes()==c.tobytes(), src
    rows.append(dict(reference=str(source),candidate=str(target),sha256=hashlib.sha256(target.read_bytes()).hexdigest(),dimensions=c.size))
print(json.dumps(rows,indent=2))
print('PASS five decoded reference textures, model-compatible 64x32 layouts; modern originals retained')
