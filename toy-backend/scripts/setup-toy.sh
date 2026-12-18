#!/usr/bin/env bash
# Clone LLVM at the pinned commit, apply the Toy backend, build llc and run the Toy tests.
#
# Usage:  toy-backend/scripts/setup-toy.sh [WORKDIR]
# Env:    TARGETS (default X86), JOBS (default nproc), SKIP_BUILD=1 to stop after patching.
# Needs:  git, cmake, python3, a C++17 compiler (ninja optional but faster).
set -euo pipefail

LLVM_COMMIT=d4b170a9dd34d1d369a858e4b29dab7b410bd01f   # commit the Toy patches were tested on
LLVM_URL=https://github.com/llvm/llvm-project.git

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
WORKDIR="${1:-$PWD/toy-llvm}"
SRC="$WORKDIR/llvm-project"
BUILD="$WORKDIR/build"
TARGETS="${TARGETS:-X86}"
JOBS="${JOBS:-$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)}"

step() { printf '\n\033[36m==> %s\033[0m\n' "$*"; }
for t in git cmake python3; do command -v "$t" >/dev/null || { echo "'$t' not found"; exit 1; }; done
mkdir -p "$WORKDIR"

# 1. Fetch exactly the pinned commit (shallow).
if [ ! -d "$SRC/.git" ]; then
  step "Fetching llvm-project @ $LLVM_COMMIT"
  mkdir -p "$SRC"
  git -C "$SRC" init -q
  git -C "$SRC" remote add origin "$LLVM_URL"
  git -C "$SRC" fetch --depth 1 origin "$LLVM_COMMIT"
  git -C "$SRC" checkout -q -B toy-backend FETCH_HEAD
else
  step "Reusing existing checkout at $SRC"
fi

# 2. Apply the Toy patches (skipped if already applied).
PATCHES=("$HERE"/../patches/*.patch)
# git am -k keeps the "[PATCH n/m]" prefix, so match "[Toy]" anywhere in the subject.
APPLIED=$(git -C "$SRC" log --oneline --fixed-strings --grep '[Toy]' | wc -l | tr -d ' ')
if [ "$APPLIED" -ge "${#PATCHES[@]}" ]; then
  step "Toy patches already applied ($APPLIED commits)"
else
  step "Applying ${#PATCHES[@]} Toy patches"
  git -C "$SRC" -c user.name=toy-setup -c user.email=toy@example.invalid \
      am -k --whitespace=nowarn "${PATCHES[@]}"
fi
[ "${SKIP_BUILD:-0}" = 1 ] && { step "Done (SKIP_BUILD=1). Sources ready in $SRC"; exit 0; }

# 3. Configure: Toy is an experimental target, selected with -march=toy.
step "Configuring (targets: $TARGETS + Toy)"
GEN=()
command -v ninja >/dev/null && GEN=(-G Ninja)
cmake -S "$SRC/llvm" -B "$BUILD" "${GEN[@]}" \
  -DCMAKE_BUILD_TYPE=Release \
  -DLLVM_TARGETS_TO_BUILD="$TARGETS" \
  -DLLVM_EXPERIMENTAL_TARGETS_TO_BUILD=Toy \
  -DLLVM_ENABLE_PROJECTS= \
  -DLLVM_INCLUDE_BENCHMARKS=OFF \
  -DLLVM_INCLUDE_EXAMPLES=OFF \
  -DLLVM_ENABLE_ASSERTIONS=ON

# 4. Build only what the Toy tests need.
step "Building llc and test tools"
# lit's LLVM config runs llvm-config to detect build features, so it must be built too.
cmake --build "$BUILD" --parallel "$JOBS" --target llc FileCheck not count llvm-config

# 5. Smoke test + lit.
step "llc -march=toy on add.ll"
"$BUILD/bin/llc" -march=toy -O2 "$HERE/../examples/add.ll" -o -

step "Running lit tests in llvm/test/CodeGen/Toy"
python3 "$BUILD/bin/llvm-lit" -v "$SRC/llvm/test/CodeGen/Toy"

printf '\n\033[32mToy backend ready.\033[0m Try:\n  %s -march=toy -O2 <file.ll> -o -\n' "$BUILD/bin/llc"