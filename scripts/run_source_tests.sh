#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../compiler"
make
python3 tests/run_tests.py
