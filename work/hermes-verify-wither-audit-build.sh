#!/bin/bash
# Ad-hoc verification build: link the wither-audit fixture against the proven
# server object set. link.txt object paths are relative to build-test/, so
# compile from there. ignore-all resolves never-called client symbols.
cd "$(dirname "$0")/../build-test" || exit 1
set -e
FLAGS=$(grep "^CXX_FLAGS" CMakeFiles/tcpe-server.dir/flags.make | sed 's/^CXX_FLAGS = //')
INCS=$(grep "^CXX_INCLUDES" CMakeFiles/tcpe-server.dir/flags.make | sed 's/^CXX_INCLUDES = //')
OBJS=$(grep -v "main_dedicated" /tmp/hermes-verify-linkobjs.txt | tr '\n' ' ')
g++ -std=gnu++14 -DSTANDALONE_SERVER -DTCPE_GLES3 -DPLATFORM_DESKTOP -DOPENGL_ES -DNO_EGL $FLAGS $INCS -Iglad/include -c ../src/client/model/geom/ModelPart.cpp -o /tmp/hermes-verify-ModelPart.o \
  && g++ -std=gnu++14 -DSTANDALONE_SERVER -DTCPE_GLES3 -DPLATFORM_DESKTOP -DOPENGL_ES -DNO_EGL $FLAGS $INCS -Iglad/include -c ../src/client/model/geom/Cube.cpp -o /tmp/hermes-verify-Cube.o \
  && g++ -std=gnu++14 -DSTANDALONE_SERVER -DTCPE_GLES3 -DPLATFORM_DESKTOP -DOPENGL_ES -DNO_EGL $FLAGS $INCS -Iglad/include -c ../src/client/model/geom/Polygon.cpp -o /tmp/hermes-verify-Polygon.o \
  && g++ -std=gnu++14 -DSTANDALONE_SERVER -DTCPE_GLES3 -DPLATFORM_DESKTOP $FLAGS $INCS ../tests/native_wither_audit.cpp \
  /tmp/hermes-verify-ModelPart.o /tmp/hermes-verify-Cube.o /tmp/hermes-verify-Polygon.o \
  $OBJS /tmp/hermes-verify-CSNH.o \
  -Wl,--unresolved-symbols=ignore-all \
  -lz -lGL -lGLESv2 -o wither_audit
echo "BUILD_EXIT=$?"
ls -la wither_audit