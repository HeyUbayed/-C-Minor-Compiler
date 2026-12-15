#!/usr/bin/env bash
set -euo pipefail
ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
cd "$ROOT"
BIN="$ROOT/compiler/build/cminorcc"
OUT="$ROOT/evidence/native"

for tool in llc as gcc; do
  if ! command -v "$tool" >/dev/null 2>&1; then
    echo "Required native tool not found: $tool" >&2
    exit 1
  fi
done

make
mkdir -p "$OUT"
llc --version > "$OUT/llc-version.txt"
as --version | sed -n '1p' > "$OUT/as-version.txt"
gcc --version | sed -n '1p' > "$OUT/gcc-version.txt"
"$BIN" --capabilities > "$OUT/capabilities.txt"

python3 compiler/tests/run_runtime_tests.py | tee "$OUT/runtime-tests.log"

SRC="$ROOT/compiler/examples/loop-function.cm"
"$BIN" --dump-tokens "$SRC" > "$OUT/loop-function.tokens"
"$BIN" --dump-ast "$SRC" > "$OUT/loop-function.ast"
"$BIN" --dump-symbols "$SRC" > "$OUT/loop-function.symbols"
"$BIN" --dump-ir "$SRC" > "$OUT/loop-function.student-ir"
"$BIN" --emit-backend-ir "$SRC" > "$OUT/loop-function.llvm.ll"
"$BIN" "$SRC" -o "$OUT/loop-function.s"
as --64 -o "$OUT/loop-function.o" "$OUT/loop-function.s"
gcc -no-pie "$OUT/loop-function.o" -o "$OUT/loop-function"

set +e
"$OUT/loop-function"
STATUS=$?
set -e
printf 'Expected process exit status: 0\nObserved process exit status: %s\n' "$STATUS" > "$OUT/loop-function-exit-status.txt"
if [ "$STATUS" -ne 0 ]; then
  echo "Loop/function-call trace returned $STATUS, expected 0" >&2
  exit 1
fi

ls -lh "$OUT/loop-function.s" "$OUT/loop-function.o" "$OUT/loop-function" > "$OUT/native-artifacts.txt"
echo "Native evidence saved under evidence/native/"
