# Aether Lang

**A statically-checked, bytecode-compiled programming language in C++17 built for physics and scientific computing.**

Aether catches dimensional errors (`m`, `s`, `kg`) at **compile time**, supports user-defined functions and recursion (`fn` / `return`), disassembles bytecode (`--dump-bytecode`), and runs on a custom stack-based VM with call frames.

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

## Roadmap
- [x] Lexer, AST parser, `if`/`else`/`while`, SI dimension checker (`m`, `s`, `kg`)
- [x] Bytecode VM, `--dump-bytecode` disassembler, `^^^` diagnostics, test suite
- [x] Functions, local frames, and recursion (`fn` / `return`)
- [ ] Extended SI units (`N`, `J`, `W`, `m/s^2`) and CSV export flag
- [ ] Split `include/aether.hpp` into separate headers + CMake build