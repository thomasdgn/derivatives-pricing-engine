#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r backend/requirements.txt
if ! command -v cmake >/dev/null; then
    python -m pip install cmake
fi
cmake -S . -B build -DWEB=ON -DCMAKE_BUILD_TYPE=Release -DPython_EXECUTABLE="$(which python)"
cmake --build build -j 2
ctest --test-dir build --output-on-failure
python -m pytest -q
npm --prefix frontend ci
npm --prefix frontend run build
