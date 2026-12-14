# C Minor Compiler — User Guide

## 1. Language profile

This compiler implements the course-defined C Minor profile in SRS v1.0. It does not claim complete ISO C23 conformance. An input is exactly one self-contained `.cm` or `.c` file. No C preprocessor is run; preprocessing directives and backslash-newline splicing are rejected.

### Types and functions

- The only value, object and parameter type is signed 32-bit `int`.
- `void` is allowed only as a function return type or the sole empty-parameter marker `(void)`.
- Functions have zero through six `int` parameters.
- Function prototypes, definitions, forward declarations, direct calls, recursion and mutual recursion are supported when calls follow a visible declaration.
- Every declared function must have one compatible definition in the same source file.
- Exactly one `int main(void)` definition is required.
- Every `int` function must have an explicit top-level `return expression;` as its final block item. Earlier returns are allowed. A `void` function may return with no expression or fall through to its closing brace.

### Keywords, identifiers and integer literals

Supported keywords: `int`, `void`, `if`, `else`, `while`, `for`, `break`, `continue`, `return`.

Identifiers begin with an ASCII letter or underscore and continue with ASCII letters, digits or underscores. Other recognized C23 reserved words are rejected as unsupported features.

Decimal integer literals are exactly `0` or a nonzero decimal digit followed by decimal digits. The maximum literal value is `2147483647`. Leading-zero, hexadecimal, binary, floating, suffixed and out-of-range forms are rejected.

### Operators and precedence (highest to lowest)

1. Primary expressions and direct calls.
2. Unary `+`, `-`, `!`.
3. `*`, `/`, `%`.
4. `+`, `-`.
5. `<`, `<=`, `>`, `>=`.
6. `==`, `!=`.
7. `&&`.
8. `||`.
9. Assignment `=` (right associative).

Binary operators associate left-to-right. Logical `&&` and `||` short-circuit. Binary operands and call arguments are evaluated left-to-right; assignment evaluates its right-hand expression before storing to its identifier.

Comparisons and logical expressions produce exactly `0` or `1`. Signed division truncates toward zero. Overflow, division by zero, `INT_MIN / -1`, and reading an uninitialized automatic `int` are undefined; acceptance tests avoid these cases.

### Statements and scopes

Blocks, mixed declarations/statements, expression statements, empty statements, `if`/`else`, `while`, `for`, `break`, `continue`, and `return` are supported. A `for` initializer can be omitted, be an expression, or be one local `int` declaration. Condition and update can independently be omitted. A variable declared in the `for` initializer is visible through the loop body and update, but not after the loop. Inner blocks may shadow outer names; redeclaration in the same scope is rejected. `break` and `continue` target the innermost enclosing loop; `continue` in a `for` loop executes its update before retesting the condition.

### Comments and whitespace

`//` and non-nested `/* ... */` comments are supported. ASCII whitespace, LF and CRLF are accepted. Comment removal preserves token boundaries. Bare CR line endings are rejected.

## 2. Excluded baseline features

No globals, arrays, pointers, structs, `char`, `bool`, floating-point types, strings, character literals, preprocessing, line splicing, external library calls, variadics, function pointers, separate translation units, bitwise operators, shifts, casts, comma operator, ternary operator, `++`, `--`, or compound assignments are included.

`printf` and other output functions are not built in. The required observable result of a program is the process exit status from `main`.

## 3. Build and invoke

From the repository root:

```bash
make
./cminorcc --version
./cminorcc --capabilities
```

Or directly:

```bash
cd compiler
make
./build/cminorcc --help
./build/cminorcc examples/factorial.cm --check
./build/cminorcc examples/factorial.cm --dump-tokens
./build/cminorcc examples/factorial.cm --dump-ast
./build/cminorcc examples/factorial.cm --dump-symbols
./build/cminorcc examples/factorial.cm --dump-ir
./build/cminorcc --emit-backend-ir examples/factorial.cm -o factorial.ll
./build/cminorcc examples/factorial.cm -o factorial.s
```

The last command requires `llc` on `PATH`. It writes a temporary LLVM IR file, invokes `llc`, converts LLVM `.prefalign` directives to GNU `.p2align`, and replaces the destination `.s` atomically only after success.

## 4. CLI flags and exit codes

- `--check`: lexer, parser and semantic analysis only; does not invoke `llc`.
- `--dump-tokens`, `--dump-ast`, `--dump-symbols`, `--dump-ir`: deterministic stage dumps to stdout.
- `--emit-backend-ir`: prints LLVM IR to stdout, or writes it to `-o PATH`.
- `--backend=llvm`: selects the implemented LLVM backend.
- `--capabilities`: reports the source profile, target, backend availability/version, exclusions and resource limits.
- `--help`, `--version`: usage and version information.
- `-o PATH`: output path for backend IR or final assembly.

Exit codes: `0` successful requested action; `1` source/file/unsupported/compiler/backend error; `2` command-line misuse. Diagnostics go to stderr. `--check` and stage actions are mutually exclusive.

## 5. Target and external tools

Target: Linux x86-64, System V AMD64 ABI, ELF. Selected backend: LLVM `llc`, using the SRS baseline flags `-O0 -mtriple=x86_64-pc-linux-gnu -filetype=asm`. GNU Binutils `as` and GCC/linker are used only on generated `.s`/`.o`, never on original C Minor input.

The compiler's generated final `.s` is GNU-compatible. LLVM `.prefalign` is an LLVM-specific directive; when present, this project replaces it with the GNU `.p2align` form. The replacement applies a fixed alignment at the directive location, stronger than LLVM’s size-dependent preferred alignment; it preserves program behavior and can add padding.

Reference native commands:

```bash
llc --version
./cminorcc examples/factorial.cm -o factorial.s
as --64 -o factorial.o factorial.s
gcc -no-pie factorial.o -o factorial
./factorial
echo $?
```

## 6. Resource limits

- Source input: 32 KiB maximum.
- Tokens: 4,000 maximum (EOF sentinel excluded).
- Block nesting: 16 levels, counting the function body as level one.
- Expression nesting: 16 levels.
- Distinct functions: 32.
- Parameters per function: 6.
- Direct local declarations per block: 64.
- Source line length: 2,048 characters.

Exceeding an implemented limit produces a controlled `LIMIT_ERROR`.

## 7. Tests

```bash
make test          # source, malformed-input and resource-boundary checks
make api-test      # API adapter tests
make runtime-test  # real llc -> .s -> GNU as -> GCC linker -> executable
```

The native runtime suite must be run in an environment where `llc`, GNU `as` and `gcc` are installed. A missing `llc` causes the suite to report SKIP; this is not a passing native acceptance test.

To capture the complete required trace through the executable stage and preserve the actual outputs/tool versions as submission evidence, run this from the repository root in WSL after the native suite passes:

```bash
bash scripts/capture_native_evidence.sh
```

The script writes its outputs under `evidence/native/`. Review the recorded expected and observed process exit statuses before submitting.
