# Aether Lang

**A statically-checked, bytecode-compiled programming language in C++17 built for physics and scientific computing.**

Aether catches dimensional errors (`m`, `s`, `kg`) at **compile time**, supports user-defined functions and recursion (`fn` / `return`), disassembles bytecode (`--dump-bytecode`), and runs on a custom stack-based VM with call frames.

> Note: Aether Lang is currently a source-distributed research/portfolio compiler (v0.3), not a packaged language runtime like Python or C++ with system installers or IDE extensions.

## Key Features
- **Compile-Time SI Dimensional Analysis**: Infers and validates physical units (`m`, `s`, `kg`) with formatted `^^^` diagnostics.
- **Functions & Recursion**: `fn` declarations, local frame slots, and recursive calls (`examples/ballistics.ae`).
- **Custom Bytecode VM & Disassembler**: `--dump-bytecode` inspects compiled instructions for functions and `main`.
- **Control Flow & Tests**: `if`/`else`, `while`, relational operators, and automated PowerShell test suite.

## Build & Run
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/main.cpp -o aether.exe
.\aether.exe .\examples\ballistics.ae
.\aether.exe --dump-bytecode .\examples\motion.ae
powershell -ExecutionPolicy Bypass -File .\tests\run_tests.ps1
```

## Design Notes & Limitations
- **Checked by tests**: `hello.ae` output verification and compile-time `DimensionError` rejection on incompatible units (`10 m + 2 s`).
- **Current SI scope**: Acceleration (`s^-2`) and derived units (`N`, `J`, `W`) are not yet modeled; `examples/ballistics.ae` uses a per-step velocity increment (`dv`) to stay dimensionally consistent.
- **Function signatures**: Parameters default to scalar dimensions in v0.3, and the compiler currently lives in a single header (`include/aether.hpp`).

## Roadmap
- [x] Lexer, AST parser, `if`/`else`/`while`, SI dimension checker (`m`, `s`, `kg`)
- [x] Bytecode VM, `--dump-bytecode` disassembler, `^^^` diagnostics, test suite
- [x] Functions, local frames, and recursion (`fn` / `return`)
- [ ] Extended SI units (`N`, `J`, `W`, `m/s^2`) and CSV export flag
- [ ] Split `include/aether.hpp` into separate headers + CMake build + GitHub Release binary
