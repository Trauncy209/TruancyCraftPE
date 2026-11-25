# Native Nether LAN protocol and operation

Native single-player and native TCPE multiplayer share authoritative worlds, with independent player membership. Both peers must negotiate native dimension protocol version 1 via the append-only Login/StartGame trailers. Java server connections keep their own authority and protocol; this extension does not implement or impersonate Java dimension packets.

## Transition contract

1. Authoritative portal contact queues a player-specific transfer after entity iteration. A legacy peer cannot enter the Nether; it remains safely in the Overworld. A legacy peer with a saved Nether position is refused without overwriting that record.
2. The server loads the destination, prepares a safe portal/return link and detaches the same player from the source. Inventory, identity and health remain server-owned. The inventory transaction nonce is renewed so rejected in-flight actions cannot strand a sequence gap.
3. A reliable ordered transition announces the new dimension and monotonic connection epoch. Gameplay frames include dimension and epoch; stale/wrong-world frames are discarded **before packet deserialization**.
4. The client replaces only its remote world/cache, retains the same LocalPlayer, clears old chunks/block updates/predictions and rebinds renderer, particles and sound. It acknowledges the new epoch.
5. Until that acknowledgement the server rejects gameplay and withholds snapshots for that player. It then sends the authoritative inventory, health, settings, time/weather and dimension-local entities. Terrain arrives through the existing authoritative chunk protocol.

## Isolation and persistence

- Each authoritative world has its own transport and listener provenance. Blocks, chunks, entity lifecycles, movement, equipment, combat effects and inventory/container replies stay in that world.
- Chat/system messages remain network-wide, wrapped separately for each recipient's current epoch.
- Both occupied worlds tick even when the host renders the other one. Empty inactive dimensions retain the previous single-player freeze behavior.
- Terrain/entities/tile entities use separate `DIM-1` storage; per-name network-player records use one shared root `players/` directory. Reconnect loads the saved dimension before StartGame. Disconnect/save/teardown cover both dimensions.
- Nether death returns a negotiated remote player to the Overworld with normal keepInventory policy. No live server deployment, account migration or production save replacement is performed by this development update.

## Acceptance

`tests/native_nether_lan.cpp` uses three real RakNet peers, including a legacy peer, and production server objects: independent transfers, inventory/health retention, fresh inventory transactions, bidirectional block isolation, global chat, stale/wrong-world input rejection, acknowledgement barrier, actual disconnect/reconnect, ordinary portal occupancy/timer, Nether death/respawn and durable teardown.

`tests/native_nether_lan_scene.cpp` starts a separate real server process and the actual initialized GLES3 app/client handler, receives terrain, renders Overworld → Nether → Overworld and verifies player identity/membership and clean disconnect. This is programmatic rendering evidence, not human visual certification.

ARM APK packaging checks do not establish physical ARM-device play. Development signatures do not establish production signing continuity. Do not claim publication from a local commit or package.
