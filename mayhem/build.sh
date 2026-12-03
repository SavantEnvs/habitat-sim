#!/usr/bin/env bash
# mayhem/build.sh — build habitat-sim's `habitat_sim` static library (and the Magnum/Corrade,
# Recast/Detour, rapidjson, tinyxml2 and zstd code it is built from) with ASan+UBSan and SanCov,
# then the libFuzzer harnesses in mayhem/fuzz and their -standalone reproducers, and the
# behavioral oracle program test.sh runs. Re-runnable and offline: the git submodules come from
# the in-image cache /opt/toolchains/deps (mayhem/deps.txt) when the checkout lacks them.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
export CC CXX
SRC="${SRC:-/mayhem}"
cd "$SRC"

# 1) Submodules: use the checkout's own when populated, else link the pinned in-image copy.
grep -v '^#' mayhem/deps.txt | while read -r name repo sha sum; do
  dst="src/deps/$name"
  cache="/opt/toolchains/deps/$name-$(echo "$sha" | cut -c1-7)/src"
  if [ -L "$dst" ] || [ -n "$(ls -A "$dst" 2>/dev/null)" ]; then continue; fi
  [ -d "$cache" ] || { echo "missing submodule $name and no cache at $cache" >&2; exit 1; }
  rmdir "$dst" 2>/dev/null || true
  ln -s "$cache" "$dst"
done

# SanCov on the project too (not only the harness), so the fuzzer sees coverage of the parsers.
COV=""
case "$LIB_FUZZING_ENGINE" in *-fsanitize=fuzzer*) COV="-fsanitize=fuzzer-no-link" ;; esac
# UBSan pointer-overflow is relaxed: rapidjson's internal::Stack (header-only, compiled into every
# habitat TU that reads JSON) computes `nullptr + n` on its first push, which halts on every JSON
# input. Everything else in ASan and UBSan stays on and halting.
# The other relaxation, -fno-sanitize=nonnull-attribute, is applied to Corrade's targets only, in
# mayhem/fuzz/CMakeLists.txt: Corrade passes nullptr with length 0 to memcpy/memcmp by design, which
# halted corrade-rc (the resource compiler run during this build).
RELAX=""
case "$SANITIZER_FLAGS" in *undefined*) RELAX="-fno-sanitize=pointer-overflow" ;; esac
FLAGS="-O1 $SANITIZER_FLAGS $RELAX $COV $DEBUG_FLAGS"

# 2) Configure + build (CMake picks the compilers from $CC/$CXX). The wrapper project in
#    mayhem/fuzz adds upstream's src/ and the harness executables on top of `habitat_sim`.
cmake -S mayhem/fuzz -B mayhem/build -G Ninja \
  -DCMAKE_BUILD_TYPE=None \
  -DCMAKE_C_FLAGS="$FLAGS" -DCMAKE_CXX_FLAGS="$FLAGS" \
  -DHS_LIB_FUZZING_ENGINE="$LIB_FUZZING_ENGINE" \
  -DHS_STANDALONE_FUZZ_MAIN="$STANDALONE_FUZZ_MAIN" \
  -DHS_LSAN_OFF="$SRC/mayhem/lsan_off.cc" \
  -DBUILD_PYTHON_BINDINGS=OFF -DBUILD_GUI_VIEWERS=OFF -DBUILD_TEST=OFF \
  -DBUILD_WITH_BULLET=OFF -DBUILD_ASSIMP_SUPPORT=OFF -DBUILD_WITH_BACKGROUND_RENDERER=OFF \
  -DBUILD_WITH_AUDIO=OFF -DBUILD_WITH_CUDA=OFF -DUSE_SYSTEM_OPENEXR=ON \
  -DBUILD_BASIS_COMPRESSOR=OFF -DCMAKE_INTERPROCEDURAL_OPTIMIZATION=OFF
cmake --build mayhem/build -j"$MAYHEM_JOBS" --target hs_fuzzers

for f in fuzz_navmesh fuzz_urdf fuzz_mp3d_house fuzz_hm3d_semantic fuzz_semantic_json fuzz_gfx_replay \
         fuzz_attributes_config fuzz_scene_dataset; do
  cp -f "mayhem/build/None/bin/$f" "$SRC/$f"
  cp -f "mayhem/build/None/bin/$f-standalone" "$SRC/$f-standalone"
done
