#!/usr/bin/env bash
set -euo pipefail

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
VENV_PYTHON="$PROJECT_ROOT/.venv/bin/python"

if [[ ! -x "$VENV_PYTHON" ]]; then
  if command -v python3.12 >/dev/null 2>&1; then
    PYTHON312="$(command -v python3.12)"
  elif command -v python3 >/dev/null 2>&1 && [[ "$(python3 -c 'import sys; print(f"{sys.version_info.major}.{sys.version_info.minor}")')" == "3.12" ]]; then
    PYTHON312="$(command -v python3)"
  else
    echo "Python 3.12 was not found. Install Python 3.12 and rerun this script." >&2
    exit 1
  fi
  "$PYTHON312" -m venv "$PROJECT_ROOT/.venv"
fi

PYTHON_VERSION="$("$VENV_PYTHON" -c 'import sys; print(f"{sys.version_info.major}.{sys.version_info.minor}")')"
if [[ "$PYTHON_VERSION" != "3.12" ]]; then
  echo "The existing .venv must use Python 3.12. Recreate it with python3.12 -m venv .venv." >&2
  exit 1
fi

cd "$PROJECT_ROOT"
"$VENV_PYTHON" -m pip install -r requirements.txt

if ! command -v cmake >/dev/null 2>&1; then
  echo "CMake was not found. Install CMake and Xcode Command Line Tools, then rerun this script." >&2
  exit 1
fi

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure

if [[ "${SKIP_EVALUATOR_TEST:-0}" != "1" ]]; then
  "$VENV_PYTHON" -m unittest discover -s tests -p test_evaluator.py -v
fi

echo "Build ready: $PROJECT_ROOT/build/morphing_optimizer"
