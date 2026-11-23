#!/bin/bash
# Nether 1:1 port verification — uses pre-compiled test binaries.
# Usage: bash verify_nether.sh   (from the tcpe/ project root)
set -e
cd "$(dirname "$0")"
BIN="tests/nether/bin"
FAIL=0

echo "=== [1/5] Tile ID integrity (71 tiles, 0 duplicates, portal@90) ==="
if $BIN/vn_tile 2>&1 | grep -q "RESULT: PASS"; then echo "OK"; else echo "FAIL"; FAIL=1; fi

echo "=== [2/5] Portal creation (obsidian frame + fire -> 6 portal tiles) ==="
if $BIN/vn_portal 2>&1 | grep -q "Portal tiles spawned: 6"; then echo "OK"; else echo "FAIL"; FAIL=1; fi

echo "=== [3/5] End-to-end portal traversal (overworld -> Nether -> overworld, 1:8 scaling) ==="
if $BIN/vn_e2e 2>&1 | grep -q "RESULT: PASS"; then echo "OK"; else echo "FAIL"; FAIL=1; fi

echo "=== [4/5] Nether terrain (netherrack/caves/lava/sand/quartz/glowstone/fortress) ==="
if $BIN/vn_terrain 123456789 2>&1 | grep -q "RESULT: PASS"; then echo "OK"; else echo "FAIL"; FAIL=1; fi

echo "=== [5/5] Overworld regression (grass/dirt/rock/water still generate) ==="
if $BIN/vn_terrain 123456789 overworld 2>&1 | grep -qE "grass|dirt|rock"; then echo "OK"; else echo "FAIL"; FAIL=1; fi

if [ $FAIL -eq 0 ]; then
  echo "VERDICT: PASS - all Nether port checks passed"
  exit 0
else
  echo "VERDICT: FAIL - one or more checks failed"
  exit 1
fi
