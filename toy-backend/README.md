# Toy LLVM Backend

A minimal 32-bit RISC tutorial backend for LLVM. It turns LLVM IR into Toy assembly with `llc -march=toy`. It is built step by step from the [LLVM Backend guide](https://mgn-git.github.io/Learning-system-programming-wiki/llvm-backend-guide.html), and every source file says which bring-up step it implements.

- **Interactive overview:** [docs/toy-backend.html](https://mgn-git.github.io/Learning-system-programming-wiki/toy-backend.html). It covers the pipeline, the component map, what changed in LLVM, and IR-to-assembly examples.
- **Step-by-step wiki:** [docs/toy-wiki.html](https://mgn-git.github.io/Learning-system-programming-wiki/toy-wiki.html). It rebuilds the backend one file at a time, shows the full class hierarchy, and traces one function end to end through every stage.
- **Pinned LLVM commit:** [`d4b170a9dd34d1d369a858e4b29dab7b410bd01f`](https://github.com/llvm/llvm-project/commit/d4b170a9dd34d1d369a858e4b29dab7b410bd01f). The patches were written and tested against this commit.

```
$ llc -march=toy -O2 examples/add.ll -o -
add:
	add	r0, r0, r1
	ret
```

## Prebuilt binaries

CI builds `llc` with the Toy backend on Linux x64, Windows x64 and macOS arm64, using the same setup scripts described below. Every build must pass the Toy lit tests and a smoke test of the packaged binary.

- **Releases:** download a package from the [Releases page](https://github.com/MGN-GIT/Learning-system-programming-wiki/releases). Each one contains `bin/llc`, the examples, the LLVM license, and a `README.txt`. `SHA256SUMS.txt` lists the checksums.
- **Development builds:** every push to `main` or PR that touches `toy-backend/` uploads the same packages as artifacts on its [Actions run](https://github.com/MGN-GIT/Learning-system-programming-wiki/actions/workflows/toy-backend.yml). They are kept for 30 days.

```
tar -xzf toy-llc-0.1.0-linux-x64.tar.gz
toy-llc-0.1.0-linux-x64/bin/llc -march=toy -O2 toy-llc-0.1.0-linux-x64/examples/add.ll -o -
```

To publish a release, push a tag that starts with `toy-v`:

```
git tag toy-v0.1.0
git push origin toy-v0.1.0
```

The workflow is `.github/workflows/toy-backend.yml`.

## Quick start

The setup script does everything:

1. Fetches LLVM at the pinned commit (a shallow fetch).
2. Applies the patches.
3. Configures LLVM with `X86` plus `Toy`.
4. Builds `llc`, `FileCheck`, `not`, `count` and `llvm-config` (lit needs it).
5. Runs the Toy lit tests.

**Windows (PowerShell):**

```powershell
git clone https://github.com/MGN-GIT/Learning-system-programming-wiki.git
cd Learning-system-programming-wiki
powershell -ExecutionPolicy Bypass -File toy-backend\scripts\setup-toy.ps1 -WorkDir C:\toy-llvm
```

**Linux / macOS:**

```bash
git clone https://github.com/MGN-GIT/Learning-system-programming-wiki.git
cd Learning-system-programming-wiki
bash toy-backend/scripts/setup-toy.sh ~/toy-llvm
```

| Option (PowerShell / bash env) | Default | Meaning |
| --- | --- | --- |
| `-WorkDir` / first argument | `./toy-llvm` | Where `llvm-project/` and `build/` are created |
| `-Targets` / `TARGETS` | `X86` | Other LLVM targets to build next to Toy |
| `-Jobs` / `JOBS` | CPU count | Parallel build jobs |
| `-SkipBuild` / `SKIP_BUILD=1` | off | Stop after the patches are applied |

You can run the script again safely. It reuses the checkout, skips patches that are already applied, and only rebuilds what changed. The first build compiles LLVM's core libraries, so it takes a while: roughly 20–60 minutes depending on the machine.

**Requirements:**
- git, CMake 3.20 or later, and Python 3
- a C++17 toolchain: Visual Studio 2022+ with "Desktop development with C++" on Windows, or gcc/clang on Linux and macOS
- Ninja (optional, but faster)

## Manual setup

If you'd rather not use the script:

```bash
git clone https://github.com/llvm/llvm-project.git && cd llvm-project
git checkout d4b170a9dd34d1d369a858e4b29dab7b410bd01f
git am -k /path/to/toy-backend/patches/*.patch
cmake -S llvm -B build -DCMAKE_BUILD_TYPE=Release \
      -DLLVM_TARGETS_TO_BUILD=X86 -DLLVM_EXPERIMENTAL_TARGETS_TO_BUILD=Toy
cmake --build build --target llc FileCheck not count llvm-config
python3 build/bin/llvm-lit -v llvm/test/CodeGen/Toy
```

## What is in this folder

```
toy-backend/
├── patches/                 git format-patch series (apply with git am -k)
│   ├── 0001-Toy-Add-tutorial-Toy-backend-assembly-output-only.patch
│   └── 0002-Toy-Fix-build-llc-data-layout-add-tests-and-README.patch
├── llvm-project/            the same 44 files, browsable, at their real LLVM paths
│   ├── llvm/lib/Target/Toy/                   the backend (36 files + README)
│   ├── llvm/test/CodeGen/Toy/                 lit tests
│   ├── llvm/include/llvm/CodeGen/CodeGenTargetMachineImpl.h   (modified)
│   ├── llvm/lib/CodeGen/CodeGenTargetMachineImpl.cpp          (modified)
│   └── llvm/tools/llc/llc.cpp                                 (modified)
├── examples/                add.ll, all.ll (every feature), all.O2.s (real -O2 output)
└── scripts/                 setup-toy.ps1, setup-toy.sh
```

`llvm-project/` is there so you can read the code on GitHub. The patches are what the scripts actually apply.

## Changes to LLVM outside `llvm/lib/Target/Toy`

Toy has no `Triple::ArchType`. It is selected by name with `-march=toy`, so `Triple.h` is not changed.

| File | Change | Why |
| --- | --- | --- |
| `CodeGenTargetMachineImpl.h/.cpp` | A new protected constructor that takes an explicit data-layout string. The old constructor delegates to it. | Without it, an unknown arch gets an empty layout, which means 64-bit pointers. |
| `tools/llc/llc.cpp` | llc takes the module's data layout from `Target->createDataLayout()` instead of `TheTriple.computeDataLayout()`. | Otherwise llc gives the module the host layout and fails with "Target-incompatible DataLayout". For in-tree targets the string should be the same; a sample of llc, Generic, AArch64 and X86 tests gave 221 passed and 0 failed. |

## The machine

- **Word and data layout:** 32-bit, little endian; data layout `e-m:e-p:32:32-i64:64-n32-S64`.
- **Registers:** `r0`–`r15`. `sp` and `lr` are reserved.
- **Arguments:** `r0`–`r3`, then 4-byte stack slots.
- **Return value:** `r0`, with `r1` as the high half of an i64.
- **Callee-saved:** `lr` and `r8`–`r11`.
- **Instructions:**
  - ALU and immediate forms
  - `mv`, `li`, `la`
  - compare-set: `seq sne slt sle sltu sleu`
  - loads and stores: `lw/lh/lhu/lb/lbu` and `sw/sh/sb`, using `off(base)` addressing
  - branches and calls: `bnez beqz j call callr ret`

## Tests

`llvm/test/CodeGen/Toy/` has four tests: `arith.ll`, `memory.ll`, `control-flow.ll` and `calls.ll`. Each one runs at `-O2` with FileCheck and at `-O0`, both with `-verify-machineinstrs`. All 4 pass.

## Limitations

- Assembly output only. There is no `.o` support, because Toy has no encodings or MC code emitter.
- No varargs, tail calls, jump tables, floating point or inline asm.
- Stack frames must fit in a 16-bit SP offset.