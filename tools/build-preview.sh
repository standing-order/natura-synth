#!/usr/bin/env bash
set -euo pipefail
# A clean Vercel build compiles the same engine; no binary is checked into Git.
NATURA_PYTHON="${NATURA_PYTHON:-python3}"
if [ ! -x .tools/venv/bin/cmake ]; then
  "$NATURA_PYTHON" -m venv .tools/venv
  .tools/venv/bin/python -m pip install cmake==4.4.4 ninja==1.13.2
fi
if [ ! -x .tools/emsdk/emsdk ]; then
  # Hosting caches can restore a partial SDK directory without its launcher.
  # This path contains only disposable, bootstrap-owned toolchain files.
  rm -rf -- .tools/emsdk
  git clone --depth 1 https://github.com/emscripten-core/emsdk.git .tools/emsdk
fi
export EMSDK_PYTHON="$NATURA_PYTHON"
.tools/emsdk/emsdk install 4.0.23
.tools/emsdk/emsdk activate 4.0.23
source .tools/emsdk/emsdk_env.sh
export PATH="$PWD/.tools/venv/bin:$PATH"
npm run generate
emcmake cmake -S . -B build/wasm -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/wasm
npm run build
