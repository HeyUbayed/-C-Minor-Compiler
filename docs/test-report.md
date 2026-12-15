# Test Report — C Minor Compiler

## 1. Validation environment

The current ZIP update was built and source-tested in a Linux x86-64 Debian 13 environment.

| Tool | Observed version/status |
|---|---|
| GNU g++ | 14.2.0 |
| GNU GCC driver | 14.2.0 |
| GNU Binutils `as` | 2.44 |
| GNU Make | Installed; version recorded by `make --version` at capture time |
| Python | 3.13.5 |
| LLVM `llc` | Not installed in this validation workspace |
| Node.js / npm | v22.16.0 / 10.9.2 |

The user's separate WSL Ubuntu terminal previously reported LLVM 23.1.6 on 21 November 2026. The updated compiler source in this ZIP has not yet been re-tested with that separate WSL installation; re-run the native suite after extracting and rebuilding this ZIP there.

## 2. Build and source tests

A clean rebuild completed successfully:

```text
make clean
make
```

The latest source test run produced:

```text
Executed 249 checks: 63 positive, 65 negative, 100 malformed/mutated, stable diagnostic/category/location checks, output preservation, GNU assembly compatibility, and deterministic stage dumps.
All source-level tests passed.

Resource boundary checks: 18
All resource boundary checks passed.
```

Breakdown:

| Test group | Count | Expected result | Observed result |
|---|---:|---|---|
| Valid source cases | 63 | All pass lexical/syntax/semantic analysis | All passed |
| Invalid source cases | 65 | All rejected with nonzero status | All rejected |
| Malformed/mutated sources | 100 | Controlled result; each case under 5 seconds | All handled; no timeout or unexpected acceptance |
| Diagnostic assertions | 14 | Twelve diagnostic classes plus related-declaration locations | All passed |
| Backend failure preservation | 1 | Nonzero status; existing `.s` unchanged; temporaries removed | Passed using controlled failing fake `llc` |
| GNU assembly compatibility | 1 | `.prefalign` normalized and `.addrsig` metadata removed; GNU `as` accepts; GCC links; executable returns 0 | Passed using controlled fake `llc` output and real GNU tools |
| Determinism | 5 actions, run twice each | Identical output for identical input | All passed |
| Resource limits | 18 boundaries | Accept at documented maximum; controlled reject over limit | All passed |
| API adapter smoke suite | 1 suite | Health, check, stages and invalid-stage behavior | Passed |

The `249` figure is the total of the source, mutation, diagnostic, cleanup, compatibility and determinism checks above; resource-limit and API checks are reported separately.

## 3. Native acceptance suite

The script `compiler/tests/run_runtime_tests.py` compiles each test with the actual `cminorcc`, assembles `.s` using GNU `as`, links `.o` using the GCC driver/system linker, runs the executable, and compares the process exit status with the expected result.

It covers 17 cases:

1. SRS Appendix B.1: precedence, comments and locals.
2. SRS Appendix B.2: prototype and recursive factorial.
3. SRS Appendix B.3: for loop, continue, shadowing and short circuit.
4. SRS Appendix B.4: int and void functions.
5. Left-to-right binary operand evaluation.
6. Left-to-right call argument evaluation.
7. Nested calls and assignment side effects.
8. Void-function fallthrough.
9. Mutual recursion.
10. `while` with `break` and `continue`.
11. Signed division and remainder sign rules.
12. Six function arguments.
13. Nested-loop `break` destination.
14. `for`-loop `continue` executing its update expression.
15. Right-associative assignment.
16. Closest-unmatched-`if` dangling-`else` binding.
17. Loop/function-call trace program.

**Real-llc result in this workspace:** all 17 source programs passed `cminorcc --check`; execution with real `llc` was SKIPPED because `llc` is not installed. This is not an SRS acceptance pass. The test runner returns status 77 for missing tools; `make runtime-test` propagates this as a nonzero Make failure.

**Supplemental native smoke test:** Clang 17.0.0 was used through a temporary `llc`-argument compatibility shim only to parse the compiler-generated LLVM IR and emit x86-64 assembly. GNU `as` 2.44 assembled the outputs, GCC 14.2.0 linked them, and all 17 executables returned exit status 0. This tests the LLVM IR/lowering and runtime semantics, but it is not a substitute for the SRS-approved `llc` executable. The exact commands/results and generated loop/function-call artifacts are under `evidence/supplemental-clang17/`.

Run in WSL after installing/configuring the course backend:

```bash
make clean
make test
make api-test
make runtime-test
```

A successful native report must list 17 observed `exit 0` results. Then run `bash scripts/capture_native_evidence.sh` from the repository root to save the native trace and backend/toolchain version evidence under `evidence/native/`.

## 4. Backend compatibility test

The source-level suite uses a controlled fake `llc` solely to check driver integration and GNU compatibility. It emits a known assembly sample containing LLVM's `.prefalign` directive. The compiler converts `.prefalign` to `.p2align` and removes LLVM-only `.addrsig` and `.addrsig_sym` metadata directives. The unit integration test uses a controlled fake `llc` sample and the real GNU assembler/GCC linker. A separate supplemental Clang 17.0.0 smoke run generated assembly from the emitted LLVM IR and all 17 executables passed; it does not replace real-`llc` verification.

## 5. Known unverified items

- Updated LLVM IR parsing and code generation by the real approved `llc` executable (reported separately by the user as LLVM 23.1.6).
- Native acceptance execution of Appendix B and other runtime tests specifically through real `llc`; the Clang 17 supplemental run is not a substitute.
- Updated `.s`, `.o`, executable and exit-status evidence for the loop/function-call trace generated specifically by real `llc` (supplemental Clang artifacts are identified separately).
- Complete multi-error parser recovery and exhaustive Appendix A coverage.
- Frontend dependency installation, production build and browser interaction (optional UI; not an SRS compiler acceptance stage).
- Institution-specific academic-integrity approval and the student's implementation walkthrough.

A requirement is not marked fully verified in the traceability ledger when its required native or student-review evidence is still outstanding.
