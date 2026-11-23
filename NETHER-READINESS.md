# Native Nether candidate — implementation and verification

Base: official `v0.5.25.6`, `e206bd2b5d1b5167ffb8c5bc215f8040bcb1d6dc`.
Branch: `nether/latest-v0.5.25.6`. Local development build; not a public release.
The original edited tree and the initial stop-ship audit remain preserved separately.

## Implemented and exercised

- Real flint-and-steel ignition, both portal axes, non-solid portal collision, neighbor stability, portal particles and registered audio.
- Queued survival transfer, safe destination/return portals and persisted portal links; exact player/entity/chunk membership and renderer/game-mode/particle rebinding.
- Separate durable `DIM-1` storage, entity/tile-entity/player state, separate-process reopen, Nether death/Overworld respawn, repeated trips and two-save isolation.
- Seeded terrain and fortress generation, clipped finite boundaries even for an infinite Overworld; subprocess seed/order/allocator matrix and independent fortress save/reload.
- Native Blaze, Ghast, Magma Cube and Pig Zombie behavior, projectiles, drops, natural spawning, functional fortress spawners, damaged-health/size/projectile serialization.
- Buckets, Nether water evaporation, quartz/wart/soul-sand resources, crafting, fuel/remainders, furnace state preservation, Nether bed explosions and ice behavior.
- Native models, animation, portal geometry/texture animation, Nether fog/no sky, decoded owner-local sound assets. Production-linked GLES3 captures and active OpenAL voices are tested; this is not a human visual or listening certification.
- Fresh Linux client/server builds and Android arm64-v8a, armeabi-v7a and x86_64 builds. APK dependency, exact payload, GLES3, signature and alignment checks pass. Android constructor/platform audio-registration crash was reproduced and fixed.
- An isolated x86_64 Android emulator launched the actual APK, opened a disposable survival save, entered the Nether through portal contact, restarted/reopened in the Nether and returned through the portal. Pulled player NBT passes length/CRC checks and records Dimension 0 and the expected return position; the separate Nether region is saved. No personal device, saves or SDK configuration was changed.

## Deliberate limits — do not hide these

- Native LAN/remote Nether transfer is NOT supported. The legacy native packet protocol has no dimension transfer contract. Transfers reject remote/client/Java-server authority and multi-player worlds rather than moving the host and corrupting the shared session. Existing native LAN and Java behavior remains separate; this candidate is not a multiplayer-Nether release.
- ARM APKs are built and structurally verified, not physically played on ARM devices. APKs are development-signed; production update-signature continuity is not established.
- The historical `native_player_inventory.cpp` Java UI regression still targets GLES1 and an obsolete bag-first layout. A GLES3 harness experiment reached a stale pixel assertion; the experiment was retained outside the source tree and the unrelated test was restored, not weakened. Native gameplay, mob combat and inventory transaction regressions pass.
- Do not treat old `REPORT.md`/audit ZIP as current implementation evidence. Current evidence is in sibling `implementation-evidence/`, `native-lifecycle-results.json`, `generation-acceptance-final.log`, `gameplay-scene-acceptance.log`, `render-acceptance-final.log`, `audio-acceptance-final.log`, `android-payload-*.json` and Android device logs.

Use backed-up saves for development testing. No public GitHub release has been created.
