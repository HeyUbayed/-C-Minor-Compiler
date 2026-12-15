#!/usr/bin/env python3
"""Native acceptance tests: cminorcc -> GNU as -> GCC linker -> executable."""
import shutil
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BIN = ROOT / "build" / "cminorcc"

CASES = {
    "B1_precedence_comments": r'''int main(void) {
    // A directive-looking #include is just a comment.
    int a = 10; /* a non-nested block comment */
    int/**/b = 2;
    int total = a + b * 3;
    if (total != 16) return 1;
    return 0;
}''',
    "B2_prototype_recursion": r'''int fact(int n);
int main(void) {
    if (fact(5) != 120) return 1;
    return 0;
}
int fact(int n) {
    if (n <= 1) return 1;
    return n * fact(n - 1);
}''',
    "B3_loops_continue_shadowing_short_circuit": r'''int main(void) {
    int sum = 0;
    int touched = 0;
    for (int i = 1; i <= 5; i = i + 1) {
        if (i == 3) continue;
        { int sum = 9; sum = sum + 1; }
        sum = sum + i;
    }
    if (0 && (touched = 1)) return 1;
    if (1 || (touched = 2)) { ; }
    if (sum != 12) return 1;
    if (touched != 0) return 1;
    return 0;
}''',
    "B4_int_and_void_functions": r'''void noop(void) { return; }
int add(int a, int b) { return a + b; }
int main(void) {
    noop();
    if (add(19, 23) != 42) return 1;
    return 0;
}''',
    "left_to_right_binary_operands": r'''int main(void) {
    int x = 1;
    int result = x + (x = 2);
    if (result != 3) return 1;
    if (x != 2) return 1;
    return 0;
}''',
    "left_to_right_call_arguments": r'''int pair(int a, int b) { return a * 10 + b; }
int main(void) {
    int x = 1;
    if (pair(x, x = 2) != 12) return 1;
    return 0;
}''',
    "nested_calls_and_assignment": r'''int add(int a, int b) { return a + b; }
int main(void) {
    int x = 4;
    if (add(x, add(x = 3, 2)) != 9) return 1;
    if (x != 3) return 1;
    return 0;
}''',
    "void_fallthrough": r'''void noop(void) { ; }
int main(void) { noop(); return 0; }''',
    "mutual_recursion": r'''int even(int n);
int odd(int n);
int even(int n) { if (n == 0) return 1; return odd(n - 1); }
int odd(int n) { if (n == 0) return 0; return even(n - 1); }
int main(void) { if (even(10) != 1) return 1; if (odd(9) != 1) return 1; return 0; }''',
    "while_break_continue": r'''int main(void) {
    int i = 0;
    int sum = 0;
    while (i < 10) {
        i = i + 1;
        if (i == 3) continue;
        if (i == 7) break;
        sum = sum + i;
    }
    if (sum != 18) return 1;
    return 0;
}''',
    "signed_division_remainder": r'''int main(void) {
    if ((-7 / 3) != -2) return 1;
    if ((-7 % 3) != -1) return 1;
    if ((7 / -3) != -2) return 1;
    if ((7 % -3) != 1) return 1;
    return 0;
}''',
    "six_function_arguments": r'''int sum(int a, int b, int c, int d, int e, int f) {
    return a + b + c + d + e + f;
}
int main(void) { if (sum(1, 2, 3, 4, 5, 6) != 21) return 1; return 0; }''',
    "nested_loop_break_target": r'''int main(void) {
    int i = 0; int sum = 0;
    while (i < 3) { int j = 0; i = i + 1;
        while (j < 3) { j = j + 1; if (j == 2) break; sum = sum + 1; }
    }
    if (sum != 3) return 1; return 0;
}''',
    "for_continue_runs_update": r'''int main(void) {
    int sum = 0;
    for (int i = 0; i < 5; i = i + 1) { if (i < 3) continue; sum = sum + i; }
    if (sum != 7) return 1; return 0;
}''',
    "assignment_right_associative": r'''int main(void) {
    int a = 0; int b = 0; int result = (a = b = 9);
    if (result != 9 || a != 9 || b != 9) return 1; return 0;
}''',
    "dangling_else_nearest_if": r'''int main(void) {
    if (1) if (0) return 1; else return 0;
    return 1;
}''',
    "loop_and_function_call_trace": (ROOT / "examples" / "loop-function.cm").read_text(encoding="ascii"),
}


def run(args, timeout=10):
    return subprocess.run(args, capture_output=True, text=True, timeout=timeout)


def main():
    if not BIN.is_file():
        raise SystemExit("Build first: make -C compiler")
    missing = [tool for tool in ("llc", "as", "gcc") if shutil.which(tool) is None]

    failures = []
    rows = []
    with tempfile.TemporaryDirectory(prefix="cminor-runtime-") as td:
        root = Path(td)
        # Run source validation even when the native backend is unavailable. This
        # keeps the language/profile checks meaningful on source-only workspaces.
        sources = {}
        for name, source in CASES.items():
            src = root / f"{name}.cm"
            src.write_text(source, encoding="ascii")
            sources[name] = src
            try:
                check = run([str(BIN), "--check", str(src)], timeout=5)
                if check.returncode != 0:
                    failures.append(f"{name}: --check exit {check.returncode}: {check.stderr.strip()}")
                    rows.append((name, "source validation failed", "--check exit 0"))
                else:
                    rows.append((name, "source validation passed", "--check exit 0"))
            except subprocess.TimeoutExpired:
                failures.append(f"{name}: source validation timed out")
                rows.append((name, "source validation timeout", "--check exit 0"))

        if missing:
            print("Source validation results:")
            for name, observed, expected in rows:
                print(f"  {name}: expected {expected}; observed {observed}")
            if failures:
                print("FAILURES:")
                for failure in failures:
                    print("  " + failure)
                return 1
            print(f"All {len(CASES)} runtime-case sources passed --check.")
            print("SKIP: native execution requires missing tools: " + ", ".join(missing))
            return 77

        rows = []
        for name, source in CASES.items():
            src = sources[name]
            asm = root / f"{name}.s"
            obj = root / f"{name}.o"
            exe = root / name
            try:
                c = run([str(BIN), str(src), "-o", str(asm)])
                if c.returncode != 0:
                    failures.append(f"{name}: compiler exit {c.returncode}: {c.stderr.strip()}")
                    rows.append((name, "compile failed", "0 expected"))
                    continue
                if ".prefalign" in asm.read_text(encoding="ascii"):
                    failures.append(f"{name}: non-GNU .prefalign directive remained in final .s")
                    rows.append((name, "non-GNU assembly", "GNU assembly"))
                    continue
                a = run([shutil.which("as"), "--64", "-o", str(obj), str(asm)])
                if a.returncode != 0:
                    failures.append(f"{name}: GNU as exit {a.returncode}: {a.stderr.strip()}")
                    rows.append((name, "assembly failed", "0 expected"))
                    continue
                l = run([shutil.which("gcc"), "-no-pie", str(obj), "-o", str(exe)])
                if l.returncode != 0:
                    failures.append(f"{name}: GCC link exit {l.returncode}: {l.stderr.strip()}")
                    rows.append((name, "link failed", "0 expected"))
                    continue
                x = run([str(exe)])
                rows.append((name, f"exit {x.returncode}", "exit 0"))
                if x.returncode != 0:
                    failures.append(f"{name}: expected process exit 0, observed {x.returncode}")
            except subprocess.TimeoutExpired:
                failures.append(f"{name}: process timed out")
                rows.append((name, "timeout", "exit 0"))
            except OSError as exc:
                failures.append(f"{name}: {exc}")
                rows.append((name, "execution error", "exit 0"))

    print("Native runtime acceptance results:")
    for name, observed, expected in rows:
        print(f"  {name}: expected {expected}; observed {observed}")
    if failures:
        print("FAILURES:")
        for failure in failures:
            print("  " + failure)
        return 1
    print(f"All {len(CASES)} native tests passed through cminorcc -> GNU as -> GCC linker -> executable.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
