#!/usr/bin/env python3
"""Decode owner-local read-only XWB samples. Does NOT claim XSB cue mapping.
No resampling, channel conversion, invented variants, or source writes.
"""
import argparse, hashlib, json, pathlib, re, subprocess, wave

def digest(p):
    h=hashlib.sha256()
    with open(p,'rb') as f:
        for chunk in iter(lambda:f.read(1024*1024),b''): h.update(chunk)
    return h.hexdigest()

def main():
    p=argparse.ArgumentParser(); p.add_argument('--decoder',required=True); p.add_argument('--bank',required=True); p.add_argument('--out',required=True); a=p.parse_args()
    tool=pathlib.Path(a.decoder).resolve(); bank=pathlib.Path(a.bank).resolve(); out=pathlib.Path(a.out); out.mkdir(parents=True,exist_ok=True)
    def info(i): return json.loads(subprocess.check_output([str(tool),'-I','-s',str(i),str(bank)],text=True))
    first=info(1); records=[]; inventory=[]
    source_hash=digest(bank)
    for i in range(1,first['streamInfo']['total']+1):
        m=first if i==1 else info(i); name=m['streamInfo']['name'] or ''; inventory.append(m)
        if not re.search(r'(^|_)(blaze|ghast|zombiepig|magmacube|slime|portal|fire)(_|$)',name): continue
        safe=re.sub(r'[^A-Za-z0-9_]', '_', name)
        dest=out/(bank.stem+'_'+str(i)+'_'+safe+'.wav')
        subprocess.run([str(tool),'-s',str(i),'-i','-o',str(dest),str(bank)],check=True,stdout=subprocess.DEVNULL)
        with wave.open(str(dest),'rb') as w:
            pcm=w.readframes(w.getnframes()); fmt=dict(channels=w.getnchannels(),sample_width=w.getsampwidth(),sample_rate=w.getframerate(),frames=w.getnframes(),duration=w.getnframes()/w.getframerate())
        assert fmt['sample_width']==2 and fmt['sample_rate']==m['sampleRate'] and fmt['channels']==m['channels']
        records.append(dict(file=dest.name,subsong=i,name=name,pcm_sha256=hashlib.sha256(pcm).hexdigest(),wav_sha256=digest(dest),**fmt))
    doc=dict(source=str(bank),source_sha256=source_hash,decoder_sha256=digest(tool),decoder_version=first['version'],group_semantics='UNVERIFIED: XSB inspection denied; names are decoder labels, not cue/weight evidence',samples=records)
    (out/(bank.stem+'-samples.tsv')).write_text(''.join('native4j.sample.'+bank.stem+'.'+str(s['subsong'])+' sounds/native4j/'+s['file']+' sounds/java/'+s['wav_sha256'][:24]+'.wav\n' for s in records))
    (out/(bank.stem+'-provenance.json')).write_text(json.dumps(doc,indent=2)+'\n')
    (out/(bank.stem+'-inventory.json')).write_text(json.dumps(inventory,indent=2)+'\n')
    assert digest(bank)==source_hash
    print(bank.name,':',len(inventory),'streams;',len(records),'authentic WAVs decoded; source unchanged')
if __name__=='__main__': main()
