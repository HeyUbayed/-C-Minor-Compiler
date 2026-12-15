# Update Notes — C Minor Compiler

The first set of changes below records the initial modification pass; the later dated section records the latest verification pass in this archive.

This archive is based on the previously supplied C-Minor-Compiler project. Existing compiler, API and frontend structure has been retained.

## Changes in this update

- Added left-to-right sequencing snapshots to student TAC for binary operands and function-call arguments, preserving completed operand values when later expressions mutate variables.
- Added bounded external-process execution with structured `execvp` arguments, timeout handling and diagnostics that include the command and exit status.
- Added LLVM `.prefalign` normalization to GNU `.p2align` before publishing final assembly. The final `.s` is installed atomically only after successful backend generation and normalization.
- Improved cleanup of temporary backend files and preservation of any existing destination assembly when backend generation fails.
- Tightened malformed integer and line-ending handling and removed undocumented parser caps that were stricter than the SRS input/function limits.
- Expanded source tests to 53 positive cases, 56 negative cases and 100 five-second-bounded malformed/mutated inputs; added 14 stable diagnostic/category/location and related-declaration assertions, GNU assembler integration and reproducibility tests.
- Added 13 real native pipeline runtime tests, including all Appendix B positive examples, sequencing cases and the loop/function-call trace.
- Updated the reports, evidence and requirement traceability ledger to distinguish source-level verification from native tests that remain pending.
- Added `scripts/capture_native_evidence.sh` for recording actual WSL tool versions and the full source-to-executable trace.

## Verification result in this update environment

- Clean build: passed.
- Source/robustness tests: 230 checks passed.
- Resource-boundary tests: 16 passed.
- API adapter smoke tests: passed.
- Real LLVM native runtime suite: skipped because `llc` was not installed in the environment used to build this archive. This is not a passing runtime result.

## Outstanding acceptance actions

Rebuild and run the native tests in the user's Ubuntu WSL environment with LLVM 23.1.6, GNU `as` and GCC. Run `bash scripts/capture_native_evidence.sh` from the repository root. Review all rows marked Partial, Native-pending, Code-inspected or Student action required in `docs/requirement-traceability.md`. Complete the academic-integrity disclosure in the format required by the course and personally review the compiler implementation.

## Additional verification pass (21 November 2026)

- Added GNU assembler normalization for LLVM-only `.addrsig` and `.addrsig_sym` metadata directives, in addition to `.prefalign` conversion.
- Counted declarations in `for` initializers against the enclosing block's 64-local limit and added regression checks for the 64/65 boundary.
- Expanded the source suite to 63 valid and 65 invalid programs, retaining 100 distinct malformed/mutated inputs with five-second timeouts. The suite now reports 249 checks.
- Expanded resource-boundary tests to 18 checks.
- Expanded native runtime acceptance examples from 13 to 17, adding nested-loop break, `for` continue/update, right-associative assignment and dangling-else behavior.
- Supplemental test with Clang 17.0.0 parsing the compiler-generated LLVM IR passed all 17 programs through GNU `as` 2.44, GCC 14.2.0 and execution (all process exit statuses 0). This is not a substitute for the SRS-required real `llc`.
- Real `llc` is still absent from the archive-validation workspace. The required approved-backend acceptance run remains pending; see `docs/FINAL_VERIFICATION_STATUS.md`.
