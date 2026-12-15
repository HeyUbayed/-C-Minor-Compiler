#!/usr/bin/env bash
set -u
printf 'System: '; uname -srm
printf 'g++: '; g++ --version 2>/dev/null | head -n1 || echo 'not found'
printf 'gcc: '; gcc --version 2>/dev/null | head -n1 || echo 'not found'
printf 'make: '; make --version 2>/dev/null | head -n1 || echo 'not found'
printf 'llc: '; if command -v llc >/dev/null 2>&1; then llc --version | head -n1; else echo 'not found (required for assembly output)'; fi
printf 'Python: '; python3 --version 2>/dev/null || echo 'not found'
printf 'Node: '; node --version 2>/dev/null || echo 'not found'
