# Project Progress — C Minor Compiler SRS v1.0

Status meanings: **Implemented** = code is present; **Source-tested** = relevant source-level tests pass; **Native-pending** = requires the real `llc -> GNU as -> linker -> executable` pipeline; **Partial** = at least one SRS detail remains incomplete; **Verified** = required expected/observed evidence is available. These statuses are not interchangeable.

| Component | Current status | Evidence in this update | Remaining work |
|---|---|---|---|
| Lexer | Source-tested | 63 valid + 65 invalid cases; 100 malformed/mutated cases; 14 diagnostic assertions for 12 error classes and related-declaration locations; preprocessing/line-splicing and malformed literal regressions | Complete lexical production and source-location audit |
| Parser / AST | Partial | AST/token dumps and source tests; controlled first-error behavior | Multi-error recovery; full Appendix A audit; parenthesization/span audit |
| Semantic analyzer / symbols | Source-tested, with partial requirements | Tests for declarations, scopes, calls, void values, return rules and diagnostics; symbol dump | Complete requirement-specific test mapping and related-declaration diagnostics |
| Student TAC IR | Source-tested | Loop/function-call and factorial IR dumps; sequencing snapshots; deterministic output tests | Inspect full IR CFG invariants and review on native acceptance results |
| LLVM IR lowering | Implemented; native-pending | LLVM IR text emitted; lowerer inspected; deterministic output checks | Validate modified IR using real `llc` 23.1.6 in WSL |
| GNU assembly compatibility | Tested with controlled backend sample | `.prefalign` conversion to `.p2align`, `.addrsig`/`.addrsig_sym` removal; fake-backend GNU test passed and supplemental Clang 17 native pipeline passed 17/17 | Validate final assembly from real LLVM backend |
| Native backend/executable | Native-pending | Native runtime test script covers 17 cases | Run `make runtime-test` with real `llc`; record exit statuses |
| CLI / diagnostics | Source-tested, with partial requirements | CLI build, stage dumps, diagnostic tests, structured argv and bounded external process | Test full option/error matrix; syntax recovery improvements |
| Resource limits | Source-tested | 18 boundary checks pass for source size, tokens, nesting, functions, parameters, locals and line length | Keep in regression suite |
| API adapter | Tested | `python3 -m api.test_api` passed | Run with real backend and updated native stages if API is submitted |
| Frontend | Not SRS acceptance-critical; not reverified here | Existing source retained | Install dependencies; build/browser tests if the UI is required |
| Documentation / traceability | Updated, partial | User guide, developer report, dependencies, test report and requirement ledger updated | Complete native evidence, student policy disclosure and walkthrough |

## Latest verification output

- Clean C++ build: passed.
- Source/robustness test runner: 249 checks passed (63 positive, 65 negative, 100 malformed/mutated, 14 stable diagnostic assertions, output preservation/cleanup, GNU assembler compatibility and deterministic stage dumps).
- Resource boundary checks: 18 passed.
- API adapter smoke tests: passed.
- Supplemental native smoke test using Clang 17.0.0 as an LLVM IR consumer/backend: 17/17 executables returned 0 via GNU `as` and GCC linker. This is not the SRS-approved real-`llc` test. Real native execution remains pending because `llc` is absent from this workspace; the earlier separate WSL environment reported LLVM 23.1.6, but updated-source native execution must still be run there.

## Next required acceptance milestone

After extracting this updated ZIP in WSL, run:

```bash
make clean
make test
make api-test
make runtime-test
```

After those commands pass, run `bash scripts/capture_native_evidence.sh` to record the loop/function-call trace and actual tool versions. Do not mark `CM-CG-001..008`, the full executable trace, or successful SRS acceptance as complete until all 17 runtime tests pass with real `llc` and the final `.s`, `.o`, executable, stage dumps and actual tool versions have been recorded. The student must also personally review the compiler design and complete the institution-specific AI/dependency disclosure.
