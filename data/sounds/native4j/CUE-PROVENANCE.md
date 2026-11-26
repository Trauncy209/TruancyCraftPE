# Native 4J cue provenance and playback policy

Canonical membership evidence: parity-finish/audio-build/verified-xsb-cues.json
(outside candidate). This is a bounded parse of the title-update minecraft.xsb,
SHA-256 97bd763789059c94148d90b21eb9841faaf7ec3352074614885093544235e2d8,
26 selected cues of 138. Xbox/Audio/SoundEngine.cpp loads this bank, not the
older root minecraft.xsb. Do not group sample filenames to reconstruct cues.

Run tools/build_native4j_cues.py to materialize cues.tsv and cue-provenance.json.
The latter embeds the exact verified records (names, sound flags, category,
volume byte, pitch, RPC codes, track flags, ordered wave membership, zero-based
indices, minimum/maximum/raw weights) and the actual parsed title-update XGS
variables, RPC points and category gains. It records every required WAV hash.
It computes whether all raw weights are 255; this is not an assumed constant.
The resident-provenance.json 'UNVERIFIED' group note is historical: that file
attests individual WAVs only. cue-provenance.json is the new cue-level evidence.

Raw sample IDs keep their existing one-based decoder stream number.
XSB bank=resident, waveIndex=N binds ONLY to native4j.sample.resident.(N+1).
WAV identity is checked against provenance, never inferred from its label.
Missing waves are decoded only with the pinned official vgmstream r2168 binary
SHA-256 e736da315053bf91796d01eca18b54cbcc2d5b328eecdaf15786e7838251f581.
Newly decoded data and hashes are recorded, not fabricated in advance.
The original resident-samples.tsv remains unchanged; cue-samples.tsv is additive,
so the existing standalone 55-sample raw platform/OpenAL regression is preserved.

Canonical dot event routing is Xbox ConvertSoundPathToName: replace '.' by '_'
and look up the exact verified cue name. Spaces stay spaces. No guessed legacy
aliases or prefix-based group memberships. Mapped cues never use synthetic
fallback if the cue manifest, chosen WAV or platform is unavailable. Only
unrelated/unmapped event names retain the existing fallback. Java server levels
never enter this native cue route; Java packet/pack/stop/category paths remain.

FAudio FACT_internal.c 730..778 seeds a weighted initial index on a NEW cue,
then type3 GetNextWave excludes that seed. Every selected event has loopCount0.
The selector performs both draws for each play and keeps no global last sample;
consecutive plays CAN repeat. Selection uses the decoded raw weight_max-min.
Do not normalize cue membership by filename or impose cross-play no-repeat.

Pitch is NOT blindly applied to all cues: the builder resolves each XSB RPC
code through the actual title-update Minecraft.xgs. Incoming multiplier becomes
12*log2(pitch) semitones (Xbox SoundEngine.cpp557..563), clamped to the variable
range and evaluated through the verified linear Pitch RPC, then added to the
sound's base cents. Without Pitch RPC, incoming pitch does nothing. Unknown
RPCs/effects/nonlinear curves fail the builder, not silently approximate.
The selected JSON explicitly contains RPC211 for the inspected Blaze/Magma
records; do not substitute an additional.xsb record lacking RPC into these
bindings. Additional-bank cues without Pitch RPC must not inherit a Pitch curve.
Gain includes parsed sound and track volume bytes plus category ancestry, using
FAudio read_volbyte/CalculateAmplitudeRatio; it is not assumed to equal one.

Xbox SoundEngine.cpp34: linear attenuation (distance0,gain1),(distance1,gain0).
Lines946..951: Ghast scaler30, default16. Native OpenAL uses its own @native4j|
tag, AL_REFERENCE_DISTANCE=0, AL_MAX_DISTANCE=30 or16, AL_ROLLOFF_FACTOR=1.
It bypasses both legacy _getVolumeMult and legacy rolloff6. Caller volume10 or2
is not preclamped. OpenAL's final source gain limiting happens after distance.
@java| tag/category/StopSound identity and voice budget remain separate.
Android SoundPool adaptation: CPU linear attenuation precedes final [0,1]
transport gain clamp, preserving >1 volume until after attenuation. SoundPool
cannot reproduce Xbox's speaker output matrix or transport gains above one;
this is an explicit backend limitation, not exact acoustic parity.

Pinned LevelRenderer.cpp3153..3158: native events1007/1008 play charge/fireball
at integer coords+0.5, volume2, triangular pitch (R1-R2)*0.2+1 and eligibility80.
Renderer-side audio RNG is separate from world/entity RNG. Eligibility80 is
never passed as an attenuation scaler. Existing packet dimension/epoch delivery
and entity event emission are coordinator-owned and not modified here.
Pinned reference has NO client handler for Blaze event1009. None is invented.

Apple/RPI native authentic cue playback is not implemented by this patch;
desktop OpenAL and PRE_ANDROID23 SoundPool are the targeted, testable backends.
Builder and tests must be executed by the coordinator before declaring delivery.
