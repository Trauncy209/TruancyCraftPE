#!/bin/bash
# Ad-hoc verification build: link the fire-spread fixture against the proven
# server object set (link.txt) + the CSNH object Minecraft.cpp.o references.
# ignore-all resolves the never-called client symbols; main_dedicated excluded.
cd "$(dirname "$0")/.." || exit 1
set -e
FLAGS=$(grep "^CXX_FLAGS" build-test/CMakeFiles/tcpe-server.dir/flags.make | sed 's/^CXX_FLAGS = //')
INCS=$(grep "^CXX_INCLUDES" build-test/CMakeFiles/tcpe-server.dir/flags.make | sed 's/^CXX_INCLUDES = //')
OBJS=$(grep -v "main_dedicated" /tmp/hermes-verify-linkobjs.txt | tr '\n' ' ')
g++ -std=gnu++14 -DSTANDALONE_SERVER $FLAGS $INCS tests/native_fire_spread.cpp \
  $OBJS /tmp/hermes-verify-CSNH.o \
  -Wl,--unresolved-symbols=ignore-all \
  -lz -lGL -lGLESv2 -o build-test/fire_spread
echo "BUILD_EXIT=$?"
ls -la build-test/fire_spread