#!/usr/bin/env python3
"""Record additional.xsb flags/RPCs without overriding canonical primary cues.
Coordinator executes; no filename grouping, decoded assets or guessed RPCs.
"""
import argparse
import json
from pathlib import Path
from native4j_xsb_cues import parse
from build_native4j_cues import ROOT, xgs

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--reference',type=Path,default=Path('/home/truancy/storage-main/RecoveredProjects/4jcraft'))
    p.add_argument('--out',type=Path,default=ROOT/'data/sounds/native4j/additional-cue-audit.json')
    a=p.parse_args()
    directory=a.reference/'Minecraft.Client/Common/res/TitleUpdate/audio'
    bank=parse(directory/'additional.xsb')
    settings=xgs(directory/'Minecraft.xgs')
    summaries=[]
    for cue in bank['cues']:
        rpcs=[dict(code=code, **settings['rpcs'][code]) for code in cue['rpc_codes']]
        pitch=[r for r in rpcs if r['parameter']==1 and r['variable']['name']=='Pitch']
        summaries.append(dict(name=cue['name'],sound_flags=cue['sound_flags'],rpc_codes=cue['rpc_codes'],
                              resolved_rpcs=rpcs,applies_incoming_pitch=bool(pitch)))
    doc=dict(method='bounded XSB/XGS parse; audit only, not runtime routing authorization',soundbank=bank,
             xgs=settings,summary=summaries,
             warning='Never apply incoming Pitch to a cue without its own Pitch RPC; never overwrite a primary-bank binding with a same-name additional-bank cue')
    a.out.parent.mkdir(parents=True,exist_ok=True);a.out.write_text(json.dumps(doc,indent=2)+'\n')
    for cue in summaries:print(cue['name'],'flags',cue['sound_flags'],'RPC',cue['rpc_codes'],'incoming_pitch',cue['applies_incoming_pitch'])

if __name__=='__main__':main()
