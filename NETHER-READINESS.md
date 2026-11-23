# Experimental native Nether — development status

Base: official GitHub release **v0.5.25.6**, commit `e206bd2b5d1b5167ffb8c5bc215f8040bcb1d6dc`.
Branch: `nether/latest-v0.5.25.6`. This is NOT a published release or a playable-Nether certification.

The original Nether changes were three-way applied to this release. Original development trees, source backup and Git bundle were retained. No gameplay repairs were bundled into the base update, so known failures remain reproducible.

Fresh Linux client and dedicated builds succeed. Linux client uses the SHA256-checked official v0.5.25.6 Linux release's Rust network shared library; this audit did not rebuild Rust or Android. All twelve newly imported C++ translation units are listed in Android.mk, but Android compilation/device gameplay remain unverified.

## Stop-ship failures
- Ordinary ignition destroys the newly created portal; the Z orientation fails validation; portal collision is solid.
- `changeDimension` leaves a real LocalPlayer removed and cross-registered; returning duplicates the Overworld entity entry.
- Renderer/particles are not rebound by transfer; arrival/return portal search and safe spawning are missing.
- Nether uses MemoryLevelStorage, with no complete two-world save/reopen/leave ownership.
- Noise objects use Random before its construction; identical seeds differ with pre-construction memory.
- Blaze/Ghast projectiles and faithful mob behavior/models/audio are incomplete.
- New mobs lose damaged health through save/load; virtual wart harvesting drops block 115 rather than seeds 372; quartz drops ore rather than item.
- Fortress spawner blocks have no working spawner tile entity. Native multiplayer dimension transfer is not implemented.

Do not test this against valuable saves. Existing `verify_nether.sh` and old portal tests are historical and do not establish playability.

Full fresh evidence and ordered acceptance gates: sibling audit directory `../REPORT.md`, `../probe-results.json`, `../client-probe-results.json`, and build/regression logs. Those files are local development evidence, not files published on GitHub.
