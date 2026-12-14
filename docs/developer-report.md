# Developer Report — C Minor Compiler

## 1. Architecture and ownership

The implementation uses C++17 and handwritten language components. The compiler does not call a pre-existing C frontend and never sends C Minor source to GCC/Clang. The student-owned stages are implemented in `compiler/src/cminorcc.cpp`.

## 2. Lexer and token model

`Lexer` scans the original byte sequence and tracks 1-based line and column locations. It recognizes the supported keywords, ASCII identifiers, decimal integer literals, punctuation, operators, comments and whitespace. It rejects reserved words outside C Minor, malformed/out-of-range literals, unsupported operators/features, preprocessing markers, source line splicing, non-ASCII bytes, bare CR line endings, unknown characters and unterminated block comments. Longest-match two-character operators are recognized before one-character punctuation. Tokens retain their lexeme and starting source location.

## 3. Parser and AST

`Parser` implements recursive descent for external function declarations/definitions, parameter lists, blocks, local declarations, statements and expressions. Expression parsing is layered by precedence; assignment recurses on its right side. The AST uses expression/statement nodes with `unique_ptr`-owned children and stores start/end source spans. Semantic analysis annotates expression result category, lvalue status and symbol resolution. The deterministic AST dump shows node/operator structure, names, symbol IDs and locations.

The parser currently reports a controlled syntax error at the first unrecoverable parse failure. It rejects invalid source and does not proceed to backend emission. Multi-error panic-mode recovery remains a known improvement rather than a claimed completed feature.

## 4. Semantic analysis and symbols

`Sem` performs a file-level function-signature pass and then walks definitions in source order while tracking function declarations visible at each point. It checks the exact `main` signature, compatible declarations/definitions, unresolved prototypes, parameter/local uniqueness, nested shadowing, declaration-before-use, function visibility and arity, assignment lvalues, void-value use, return forms/final return, and loop-only `break`/`continue`. Nested lexical environments use a stack of maps. Symbol records retain IDs, names, kinds, lexical-scope labels, locations, signatures and definition state. A deterministic resolved-use table maps identifier/function references to symbol IDs and use locations.

## 5. Student IR and sequencing correction

`IRGen` translates AST nodes into a separate three-address instruction stream. Operands are constants, unique `vN` local/parameter identities, or `tN` temporaries. Control flow uses explicit labels, branches, conditional branches, calls and returns. Short-circuit `&&`/`||` are lowered to branch-specific paths and boolean normalization, not eager binary operations. `break` and `continue` use loop-specific destinations; `for`-loop `continue` targets the update block.

A sequencing defect was corrected: an identifier-valued left binary operand or earlier call argument must be captured before evaluating a later expression that may modify that variable. The IR generator now snapshots each completed binary operand and each completed call argument into a fresh temporary. Regression cases cover `x + (x = 2)`, `pair(x, x = 2)`, and nested calls with assignments. This implements the explicit left-to-right evaluation rule in CM-EXP-006/007.

## 6. LLVM lowering

`Lower` converts student TAC to textual LLVM IR. It uses `i32` for C Minor integers, `i1` for comparisons/branch predicates, `zext` for normalized boolean results, opaque-pointer storage with `alloca`/`load`/`store`, signed division/remainder, direct calls, branches and returns. The TAC-to-LLVM translation is written in this project. `llc` is the selected machine-code backend only; it handles native instruction selection, register allocation, ABI and assembly emission.

The updated source includes a backend-assembly compatibility step. LLVM can emit `.prefalign <log2_align>, <end_sym>, nop`, which is an LLVM assembler extension rather than a GNU `as` directive. The driver replaces this with `.p2align <log2_align>` before atomically installing the `.s`. This applies a fixed alignment at the directive location. It is stronger than LLVM’s size-dependent preferred alignment and may add padding, but it does not change source-language behavior. The normalizer also removes LLVM MC `.addrsig` and `.addrsig_sym` metadata directives, which GNU `as` does not implement and which are not needed for this ordinary ELF executable. Unsupported/malformed `.prefalign` forms fail rather than leaving non-GNU syntax in the output.

**Verification boundary:** the build workspace used for this update does not have a real `llc` executable. The normalization path is tested using a controlled fake `llc` that emits `.prefalign`, followed by the real GNU assembler, GCC linker and execution. The full native suite is provided and must be run with the installed course-compatible LLVM version before claiming backend acceptance.

## 7. Driver and external processes

The CLI supports the required stage actions and default assembly output. External programs are invoked using structured `fork`/`execvp` argument arrays, not shell command interpolation. The process runner captures stdout/stderr and applies a bounded timeout. External backend diagnostics include the tool command/arguments and exit status. LLVM IR and assembly are temporary files; on backend failure, timeout, invalid assembly normalization or output error, temporary files are cleaned and a pre-existing destination `.s` is preserved. Final assembly replacement uses a same-directory rename.

## 8. API and frontend

The FastAPI service is an adapter, not a compiler stage. It writes temporary source files, calls the actual CLI with fixed argument arrays and returns only artifacts created by those commands. The React/TypeScript frontend provides the browser UI for the compiler stages. The API adapter tests pass in the current validation workspace. The web frontend remains optional to the SRS baseline; its build/browser test status is recorded separately and is not represented as an SRS compiler requirement.

## 9. Verification results and remaining limits

The current modified source passed 249 source/robustness checks, 18 resource-boundary checks and the API adapter smoke tests. A supplemental Clang 17.0.0 IR-to-assembly smoke run passed all 17 native cases through real GNU `as`, GCC linking and execution (all exit statuses 0); this is explicitly not the required real-`llc` SRS acceptance test. The test suite covers 63 positive cases, 65 negative cases, 100 distinct malformed/mutated sources with five-second timeouts, stable diagnostic-code/location assertions, failure preservation and cleanup, GNU assembly conversion, and deterministic stage outputs. The 17-case native runtime acceptance script covers Appendix B.1-B.4, sequencing regressions, void fallthrough, mutual recursion, nested loops, while/break/continue, for-continue/update, signed division/remainder, six arguments, assignment associativity, dangling-else binding, and the loop/function-call sample. All 17 cases passed with the supplemental Clang 17 shim; the required real-`llc` execution remains unverified because no `llc` executable was available in this workspace.

Remaining work before SRS acceptance:

- Run the native runtime suite using the real installed LLVM `llc`, GNU `as`, GCC driver and linker; do not treat the Clang shim as approved-backend evidence.
- Capture updated `.s`, `.o`, executable and exit-status evidence for the loop/function-call trace generated by real `llc`.
- Review parser multi-error recovery and the full normative grammar/semantic coverage matrix.
- Complete the requirement ledger based on observed native results.
- Check frontend dependencies/build only if the optional UI is part of the submission.
- Have the student review, understand and disclose AI assistance and all dependencies under the institution/course policy; the student walkthrough cannot be replaced by this report.

## 10. Academic-integrity disclosure

AI assistance was used to audit the SRS, review and modify the compiler source, add regression/native test scripts, and revise documentation. The student must review this description against the institution/course policy, add any required detail, disclose it in the required location, and personally demonstrate understanding of each compulsory component. Do not describe the entire implementation as unaided student work.
