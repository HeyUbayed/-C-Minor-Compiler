# Dependencies and Third-Party Components

## 1. Compulsory compiler toolchain

| Component | Purpose | Required boundary | Version recorded for this update |
|---|---|---|---|
| GNU g++ / C++17 standard library | Build student compiler source | Compiler implementation | GNU g++ 14.2.0 in update validation workspace |
| GNU Make | Reproducible build/test orchestration | Build utility | Installed |
| LLVM `llc` | Selected native backend; consumes only student-generated LLVM IR | Backend family permitted by SRS | Not installed in update validation workspace; user's separate WSL setup reported LLVM 23.1.6 on 2026-11-21; re-test updated source there |
| GNU Binutils `as` | Assemble generated `.s` to `.o` | Only generated assembly, never source | GNU Binutils 2.44 in update validation workspace |
| GCC driver and system linker | Link generated `.o` to executable | Only generated object/assembly, never C Minor source | GCC 14.2.0 in update validation workspace |
| Python 3 | Run test and API scripts | Test tooling / optional API | Python 3.13.5 in update validation workspace |

SRS reference backend release: LLVM 23.1.3. SRS v1.0 permits a different release of the same backend family when the installed version, target and successful compatibility tests are documented. The user's earlier WSL output identified LLVM 23.1.6; the native test script must be run on the updated project in that environment before compatibility is claimed.

## 2. Student-owned compiler components

The following are implemented in `compiler/src/cminorcc.cpp`:

- Lexer and token policy.
- Recursive-descent parser and AST construction.
- Semantic analysis, function signatures, lexical scopes and symbol resolution.
- Three-address student IR and explicit control flow.
- Student-owned TAC-to-LLVM IR lowering.
- Driver, diagnostics, temporary-file handling and backend integration.

No existing C frontend, C-to-LLVM translator, or third-party C Minor compiler is used. LLVM is used as the approved native backend only.

## 3. Optional API dependencies

`api/requirements.txt` specifies supported ranges, not a fully pinned lockfile:

| Package | Declared range | Purpose | Upstream license (package-level) |
|---|---|---|---|
| FastAPI | `>=0.110,<1` | HTTP API | MIT |
| Uvicorn | `>=0.27,<1` | ASGI server | BSD-3-Clause |
| Pydantic | `>=2.6,<3` | Request/response validation | MIT |

Transitive API dependencies are installed by pip and are not individually vendored in this ZIP. Capture `pip freeze` and check the license files for the exact resolved environment if the API is part of the submitted deliverable.

## 4. Optional frontend dependencies

Versions are specified in `frontend/package.json`; this repository does not bundle `node_modules`.

| Package | Declared version | Purpose | Upstream package license (verify exact installed package metadata) |
|---|---|---|---|
| React / React DOM | `^18.3.1` | UI framework | MIT |
| `@monaco-editor/react` | `^4.7.0` | Monaco editor React wrapper | MIT |
| `lucide-react` | `^0.468.0` | Icons | ISC |
| React Router DOM | `^6.28.1` | Client-side navigation | MIT |
| TypeScript | `~5.7.2` | Type checking / compilation | Apache-2.0 |
| Vite | `^6.0.7` | Frontend dev/build | MIT |
| `@vitejs/plugin-react` | `^4.3.4` | Vite React integration | MIT |
| React type packages | `^18.3.x` | Type declarations | MIT |

The frontend and API are auxiliary project components; they are not required by the C Minor Compiler SRS baseline. If included in the final course submission, retain upstream license/notice files for the resolved dependencies.

## 5. AI and reused-material disclosure

AI assistance was used to audit, modify and test portions of the project and to revise documentation. This is disclosed in `docs/developer-report.md`. The student must check the institution/course policy, add the required attribution format/details, and be prepared to explain all compulsory compiler stages. No third-party compiler frontend or C Minor backend-lowering library is used.

## 6. References

- LLVM `llc` command guide: https://llvm.org/docs/CommandGuide/llc.html
- LLVM assembly extensions (including `.prefalign`): https://llvm.org/docs/Extensions.html
- GNU assembler manual: https://sourceware.org/binutils/docs/as/
- GCC driver documentation: https://gcc.gnu.org/onlinedocs/gcc/Overall-Options.html
- FastAPI license: https://github.com/fastapi/fastapi/blob/master/LICENSE
- React license: https://github.com/facebook/react/blob/main/LICENSE
- Monaco Editor license: https://github.com/microsoft/monaco-editor/blob/main/LICENSE.txt
- Vite license: https://github.com/vitejs/vite/blob/main/LICENSE.md
