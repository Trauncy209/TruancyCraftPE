#!/usr/bin/env python3
"""Validate generated PCM identity/format, NOT denied XSB inspection or cue mapping."""
import hashlib,json,pathlib,wave,unittest
root=pathlib.Path(__file__).resolve().parents[1]
class Samples(unittest.TestCase):
    def test_pcm_integrity(self):
        out=root/'data/sounds/native4j'
        provenance=json.loads((out/'resident-provenance.json').read_text())
        self.assertEqual(provenance['decoder_version'],'r2168')
        self.assertEqual(len(provenance['samples']),55)
        self.assertIn('UNVERIFIED',provenance['group_semantics'])
        for sample in provenance['samples']:
            path=out/sample['file']
            self.assertEqual(hashlib.sha256(path.read_bytes()).hexdigest(),sample['wav_sha256'])
            with wave.open(str(path),'rb') as wav:
                self.assertEqual((wav.getnchannels(),wav.getsampwidth(),wav.getframerate(),wav.getnframes()),(sample['channels'],sample['sample_width'],sample['sample_rate'],sample['frames']))
                pcm=wav.readframes(wav.getnframes())
            self.assertEqual(hashlib.sha256(pcm).hexdigest(),sample['pcm_sha256'])
            self.assertEqual(sample['duration'],sample['frames']/sample['sample_rate'])
        rows=[line.split() for line in (out/'resident-samples.tsv').read_text().splitlines()]
        self.assertEqual(len(rows),55)
        self.assertEqual(len({row[0] for row in rows}),55)
        for id,path,transport in rows:
            self.assertTrue(id.startswith('native4j.sample.resident.'))
            self.assertTrue((root/'data'/path).is_file())
            self.assertRegex(transport,r'^sounds/java/[0-9a-f]{24}\.wav$')
    @unittest.skip('XSB inspection command denied; no verified event table or variant weights; NOT a passed parity gate')
    def test_reference_cue_groups_and_weights(self): pass
if __name__=='__main__':unittest.main()
