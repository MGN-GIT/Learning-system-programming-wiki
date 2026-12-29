# Learning System Programming Wiki

Wiki documentation for LLVM, computer architecture, operating systems and related topics, plus a working tutorial LLVM backend.

- [Browse the computer systems, ISAs, C++, and LLVM documentation](https://mgn-git.github.io/Learning-system-programming-wiki/)
- [Browse all GitHub Wiki pages](https://github.com/MGN-GIT/Learning-system-programming-wiki/wiki)

## Guides (`docs/`)

| Guide | Page |
| --- | --- |
| Computer Organization & Architecture | [computer-architecture.html](https://mgn-git.github.io/Learning-system-programming-wiki/computer-architecture.html) |
| Hexagon ISA | [hexagon-isa.html](https://mgn-git.github.io/Learning-system-programming-wiki/hexagon-isa.html) |
| Operating Systems | [operating-systems.html](https://mgn-git.github.io/Learning-system-programming-wiki/operating-systems.html) |
| C++ for LLVM Development | [cpp-guide.html](https://mgn-git.github.io/Learning-system-programming-wiki/cpp-guide.html) |
| LLVM IR | [llvm-ir.html](https://mgn-git.github.io/Learning-system-programming-wiki/llvm-ir.html) |
| LLVM Backend | [llvm-backend-guide.html](https://mgn-git.github.io/Learning-system-programming-wiki/llvm-backend-guide.html) |
| MLIR: Theory and Hands-on Labs (concepts plus labs built on the Toy compiler) | [mlir.html](https://mgn-git.github.io/Learning-system-programming-wiki/mlir.html) |
| Linking and Object Files (ELF, COFF/PE, memory layout) | [linking.html](https://mgn-git.github.io/Learning-system-programming-wiki/linking.html) |
| ARMv8-A AArch64 ISA (registers, exception levels, MMU, TrustZone, intrinsics) | [armv8.html](https://mgn-git.github.io/Learning-system-programming-wiki/armv8.html) |
| Compiler Optimization Fundamentals (beginner guide: pipeline, SSA, dataflow, loops, alias analysis, UB/poison, register allocation, with diagrams and real LLVM output) | [compiler-fundamentals.html](https://mgn-git.github.io/Learning-system-programming-wiki/compiler-fundamentals.html) |
| **Toy Backend Wiki (project)** | [toy-wiki.html](https://mgn-git.github.io/Learning-system-programming-wiki/toy-wiki.html) |

## Toy LLVM backend (`toy-backend/`)

A minimal 32-bit RISC target built step by step from the LLVM Backend guide. `llc -march=toy` compiles LLVM IR to Toy assembly, and it comes with 4 lit tests that pass at `-O0` and `-O2`.

One command fetches LLVM at the pinned commit (`d4b170a9dd34`), applies the patches, builds `llc` and runs the tests:

```powershell
# Windows
powershell -ExecutionPolicy Bypass -File toy-backend\scripts\setup-toy.ps1 -WorkDir C:\toy-llvm
```

```bash
# Linux / macOS
bash toy-backend/scripts/setup-toy.sh ~/toy-llvm
```

See [toy-backend/README.md](toy-backend/README.md) for the folder layout, the changes made to LLVM, manual setup and limitations.

## Repository layout

```
docs/          GitHub Pages site (one HTML file per guide, plus index.html)
toy-backend/   Toy backend: patches, browsable sources, examples, setup scripts
```
