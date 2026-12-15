#!/usr/bin/env bash
# mayhem/build.sh — build PlotJuggler's pj_datastore (+ the plotjuggler_sdk pj_base and nanoarrow it links),
# pj_marketplace's archive extractor, pj_scene3D's URDF parser, pj_scene2D's JPEG/PNG codecs
# pj_app's layout-file readers and pj_scripting's Luau filter and marker engines through mayhem/CMakeLists.txt:
#   mayhem/out/fuzz   sanitized + SanCov: the fuzz harnesses and their -standalone reproducers
#   mayhem/out/tests  upstream's Release flags: its gtest runners for the fuzzed modules (run by mayhem/test.sh)
# Every fuzz and -standalone binary links mayhem/lsan_off.cc (LeakSanitizer off; see mayhem/CMakeLists.txt).
# Offline: every source the upstream CMake would download comes from /opt/toolchains/deps (Dockerfile).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE STANDALONE_FUZZ_MAIN MAYHEM_JOBS COVERAGE_FLAGS

SRC="${SRC:-/mayhem}"
cd "$SRC"
DEPS=/opt/toolchains/deps
SDK="$DEPS/plotjuggler_sdk-1.2.0/src"
NANOARROW="$DEPS/nanoarrow-0.9.0/src"
TSL="$DEPS/tsl-robin-map-1.4.0"

common=(
  -G Ninja -S mayhem
  -DCMAKE_BUILD_TYPE=None
  -DPJ_SDK_SRC="$SDK"
  -DFETCHCONTENT_SOURCE_DIR_NANOARROW="$NANOARROW"
  -DFETCHCONTENT_FULLY_DISCONNECTED=ON
  -DCMAKE_PREFIX_PATH="$TSL"
  -DPJ_LUAU_PREFIX="$DEPS/luau-0.747"
  -DPJ_POCKETFFT_INCLUDE_DIR="$DEPS/pocketfft-4d865cb/src"
)

# SanCov edges for the whole project (not only the harness), but only when a sanitizer runtime is linked:
# an explicit empty SANITIZER_FLAGS builds a plain, uninstrumented project.
fuzz_flags="$SANITIZER_FLAGS $DEBUG_FLAGS"
[ -n "$SANITIZER_FLAGS" ] && fuzz_flags="$fuzz_flags -fsanitize=fuzzer-no-link"

cmake -B mayhem/out/fuzz "${common[@]}" \
  -DPJ_MAYHEM_FUZZ=ON -DPJ_MAYHEM_TESTS=OFF \
  -DPJ_FUZZ_ENGINE="$LIB_FUZZING_ENGINE" -DPJ_STANDALONE_MAIN="$STANDALONE_FUZZ_MAIN" \
  -DCMAKE_C_FLAGS="$fuzz_flags" -DCMAKE_CXX_FLAGS="$fuzz_flags"
cmake --build mayhem/out/fuzz -j"$MAYHEM_JOBS"

for h in fuzz_arrow_ipc_import fuzz_marker_topic_metadata fuzz_plugin_archive_extract fuzz_urdf_parser fuzz_image_codecs fuzz_layout_xml fuzz_luau_filter_module fuzz_marker_script; do
  install -m 0755 "mayhem/out/fuzz/$h" "/mayhem/$h"
  install -m 0755 "mayhem/out/fuzz/$h-standalone" "/mayhem/$h-standalone"
done

# Functional oracle: upstream's own gtests for every fuzzed module, with upstream's normal flags (its build.sh and
# CI build and run them as CMAKE_BUILD_TYPE=Release).
cmake -B mayhem/out/tests "${common[@]}" \
  -DPJ_MAYHEM_FUZZ=OFF -DPJ_MAYHEM_TESTS=ON -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_FLAGS="$COVERAGE_FLAGS" -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS"
cmake --build mayhem/out/tests -j"$MAYHEM_JOBS" --target pj_mayhem_tests
