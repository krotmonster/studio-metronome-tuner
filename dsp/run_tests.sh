#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$SCRIPT_DIR/build"
mkdir -p "$BUILD_DIR"

CXX_BIN="${CXX:-clang++}"
if ! command -v "$CXX_BIN" >/dev/null 2>&1; then
  CXX_BIN="g++"
fi

"$CXX_BIN" -std=c++17 -O2 -Wall -Wextra \
  -I"$SCRIPT_DIR/include" \
  "$SCRIPT_DIR/src/metronome_engine.cpp" \
  "$SCRIPT_DIR/src/yin_pitch_detector.cpp" \
  "$SCRIPT_DIR/src/auto_bpm_detector.cpp" \
  "$SCRIPT_DIR/src/dsp_bridge.cpp" \
  "$SCRIPT_DIR/tests/dsp_tests.cpp" \
  -o "$BUILD_DIR/dsp_tests"

"$BUILD_DIR/dsp_tests"
