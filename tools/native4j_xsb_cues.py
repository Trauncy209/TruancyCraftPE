#!/usr/bin/env python3
"""Bounds-checked XACT cues, following FAudio FACT_internal.c.
Only simple cues and PLAYWAVE forms used by this corpus are accepted.
Unknown event forms fail rather than inventing mappings or weights.
"""
from pathlib import Path
import argparse,hashlib,json,struct
class Reader:
 def __init__(self,data,endian,pos=0):self.d,self.e,self.p=data,endian,pos
 def get(self,fmt):
  n=struct.calcsize(fmt);assert 0<=self.p<=len(self.d)-n,(self.p,fmt,len(self.d))
  v=struct.unpack_from(self.e+fmt,self.d,self.p);self.p+=n
  assert len(v)==1
  return v[0]
 def at(self,pos):return Reader(self.d,self.e,pos)
 def text(self,pos,maxlen=256):
  assert 0<=pos<len(self.d);end=self.d.find(b'\0',pos,min(pos+maxlen,len(self.d)));assert end>=pos
  return self.d[pos:end].decode('ascii')
def wanted(name):
 return name.startswith(('mob_ghast_','mob_blaze_','mob_magmacube_','mob_zombiepig_','portal_')) or name in {'mob_slime','mob_slimeattack','fire_fire','fire_ignite','liquid_lava','liquid_lavapop','random_fizz'}
def parse(path):
 data=path.read_bytes();assert data[:4] in (b'SDBK',b'KBDS');r=Reader(data,'<' if data[:4]==b'SDBK' else '>',4)
 version,tool,crc=r.get('H'),r.get('H'),r.get('H');timestamp=r.get('Q');platform=r.get('B')
 simple,complex_=r.get('H'),r.get('H');r.get('H');total=r.get('H');nb=r.get('B');ns=r.get('H');namebytes=r.get('H');r.get('H')
 fields=['simple','complex','names','unknown','variation','transition','wavebanks','hash','name_indices','sounds'];offsets={k:r.get('i') for k in fields};bankname=r.text(r.p,64)
 assert total==simple+complex_ and complex_==0 and 0<nb<16
 banks=[r.text(offsets['wavebanks']+64*i,64) for i in range(nb)]
 cues=[]
 for i in range(total):
  namepos=r.at(offsets['name_indices']+i*6).get('I');name=r.text(namepos)
  if not wanted(name):continue
  q=r.at(offsets['simple']+5*i);cueflags,code=q.get('B'),q.get('I');assert cueflags&4,(name,cueflags)
  s=r.at(code);flags=s.get('B');category=s.get('H');volume=s.get('B');pitch=s.get('h');priority=s.get('B');length=s.get('H')
  tracks=s.get('B') if flags&1 else 1;simplewave=None
  if not flags&1:simplewave=(s.get('H'),s.get('B'))
  rpc=[]
  if flags&14:
   start=s.p;size=s.get('H')
   if flags&2:rpc += [s.get('I') for _ in range(s.get('B'))]
   if flags&4:
    for _ in range(tracks):rpc += [s.get('I') for _ in range(s.get('B'))]
   assert not flags&8,'unsupported RPC flag'
   assert s.p==start+size,(name,'RPC size',s.p,start+size)
  if flags&16:
   start=s.p;size=s.get('H');count=s.get('B');[s.get('I') for _ in range(count)];assert s.p==start+size
  events=[]
  if simplewave:
   wave,bank=simplewave;assert bank<len(banks)
   events.append({'type':2,'variation_type':None,'loop_count':0,'timestamp':0,'waves':[{'bank':banks[bank],'index':wave,'weight_min':0,'weight_max':255,'weight':255}]})
  else:
   for track in range(tracks):
    trackvol=s.get('B');eventcode=s.get('I');filter_flags=s.get('H');frequency=s.get('H');t=r.at(eventcode)
    for _ in range(t.get('B')):
     info=t.get('I');typ=info&31;timestamp=(info>>5)&65535;randomoff=t.get('H');assert t.get('B')==255
     assert typ in (2,3,4,6),(name,'unsupported event',typ,eventcode)
     waveflags=t.get('B');loop=t.get('B');position=t.get('H');angle=t.get('H');waves=[];variation=None;effects=None
     if typ in (2,4):
      wave,bank=t.get('H'),t.get('B');assert bank<len(banks);waves=[{'bank':banks[bank],'index':wave,'weight_min':0,'weight_max':255,'weight':255}]
     if typ in (4,6):
      lo,hi=t.get('h'),t.get('h');vlo,vhi=t.get('B'),t.get('B');flo,fhi,qlo,qhi=[t.get('f') for _ in range(4)];effectflags=t.get('H');effects={'pitch':[lo,hi],'volume_bytes':[vlo,vhi],'frequency':[flo,fhi],'q':[qlo,qhi],'flags':effectflags}
     if typ in (3,6):
      variationinfo=t.get('I');count=variationinfo&65535;assert 0<count<1024;variation=(variationinfo>>16)&7;unknown=t.get('I')
      for _ in range(count):
       wave,bank,minimum,maximum=t.get('H'),t.get('B'),t.get('B'),t.get('B');assert bank<len(banks) and maximum>=minimum
       waves.append({'bank':banks[bank],'index':wave,'weight_min':minimum,'weight_max':maximum,'weight':maximum-minimum})
     assert waves and sum(w['weight'] for w in waves)>0
     events.append({'type':typ,'track':track,'track_volume_byte':trackvol,'filter_flags':filter_flags,'frequency':frequency,'timestamp':timestamp,'random_offset':randomoff,'wave_flags':waveflags,'loop_count':loop,'position':position,'angle':angle,'variation_type':variation,'effects':effects,'waves':waves})
  assert events and code+length<=len(data)
  cues.append({'name':name,'cue_index':i,'cue_flags':cueflags,'sound_offset':code,'sound_flags':flags,'category':category,'volume_byte':volume,'pitch':pitch,'priority':priority,'rpc_codes':rpc,'events':events})
 return {'source':str(path),'sha256':hashlib.sha256(data).hexdigest(),'version':version,'tool_version':tool,'bank':bankname,'wavebanks':banks,'cue_count':total,'selected_cue_count':len(cues),'offsets':offsets,'cues':cues}
def main():
 p=argparse.ArgumentParser();p.add_argument('--reference',default='/home/truancy/storage-main/RecoveredProjects/4jcraft');p.add_argument('--out',required=True);a=p.parse_args();root=Path(a.reference)
 path=root/'Minecraft.Client/Common/res/TitleUpdate/audio/minecraft.xsb';parsed=parse(path)
 # Xbox/Audio/SoundEngine.cpp explicitly loads this title-update sound bank.
 source=root/'Minecraft.Client/Xbox/Audio/SoundEngine.cpp';text=source.read_text(errors='replace');assert 'GAME:\\\\res\\\\TitleUpdate\\\\audio\\\\minecraft.xsb' in text
 doc={'method':'FAudio bounded XSB simple-cue/play-wave decoding; Xbox SoundEngine title-update bank choice','routing_source':str(source),'routing_sha256':hashlib.sha256(source.read_bytes()).hexdigest(),'soundbank':parsed}
 out=Path(a.out);out.parent.mkdir(parents=True,exist_ok=True);out.write_text(json.dumps(doc,indent=2)+'\n')
 print('PASS decoded',parsed['selected_cue_count'],'Nether cues from',parsed['cue_count'],'title-update cues')
 for c in parsed['cues']:print(c['name'],[(e['variation_type'],[(w['bank'],w['index'],w['weight']) for w in e['waves']]) for e in c['events']])
if __name__=='__main__':main()
