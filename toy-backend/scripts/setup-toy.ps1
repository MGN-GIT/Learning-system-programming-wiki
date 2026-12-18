<#
.SYNOPSIS
  Clone LLVM at the pinned commit, apply the Toy backend, build llc and run the Toy tests.

.EXAMPLE
  powershell -ExecutionPolicy Bypass -File toy-backend\scripts\setup-toy.ps1
  powershell -ExecutionPolicy Bypass -File toy-backend\scripts\setup-toy.ps1 -WorkDir D:\toy -Jobs 16

.NOTES
  Requires: git, cmake, python 3, and a C++ toolchain (Visual Studio 2022+ with
  "Desktop development with C++", or Ninja + clang/MSVC on PATH).
  The first build compiles LLVM's core libraries and takes a while; later runs
  only rebuild what changed.
#>
param(
  [string]$WorkDir  = (Join-Path (Get-Location) "toy-llvm"),
  [string]$Targets  = "X86",        # host target(s) built alongside Toy; keep small for speed
  [string]$Config   = "Release",
  [int]   $Jobs     = [Environment]::ProcessorCount,
  [switch]$SkipBuild
)

$ErrorActionPreference = "Stop"
# The LLVM commit the Toy patches were written and tested against.
$LlvmCommit = "d4b170a9dd34d1d369a858e4b29dab7b410bd01f"
$LlvmUrl    = "https://github.com/llvm/llvm-project.git"

$Here    = Split-Path -Parent $MyInvocation.MyCommand.Path
$Patches = Get-ChildItem (Join-Path $Here "..\patches\*.patch") | Sort-Object Name
$Src     = Join-Path $WorkDir "llvm-project"
$Build   = Join-Path $WorkDir "build"

function Step($m) { Write-Host "`n==> $m" -ForegroundColor Cyan }
function Run { param([string]$Exe, [string[]]$ArgList)
  & $Exe @ArgList
  if ($LASTEXITCODE -ne 0) { throw "$Exe $($ArgList -join ' ') failed (exit $LASTEXITCODE)" }
}

foreach ($tool in "git","cmake","python") {
  if (-not (Get-Command $tool -ErrorAction SilentlyContinue)) { throw "'$tool' not found on PATH" }
}
New-Item -ItemType Directory -Force $WorkDir | Out-Null

# 1. Fetch exactly the pinned commit (shallow: ~a few hundred MB instead of several GB).
if (-not (Test-Path (Join-Path $Src ".git"))) {
  Step "Fetching llvm-project @ $LlvmCommit"
  New-Item -ItemType Directory -Force $Src | Out-Null
  Run git @("-C", $Src, "init", "-q")
  Run git @("-C", $Src, "remote", "add", "origin", $LlvmUrl)
  Run git @("-C", $Src, "fetch", "--depth", "1", "origin", $LlvmCommit)
  Run git @("-C", $Src, "checkout", "-q", "-B", "toy-backend", "FETCH_HEAD")
} else {
  Step "Reusing existing checkout at $Src"
}

# 2. Apply the Toy patches (skipped if already applied).
# git am -k keeps the "[PATCH n/m]" prefix, so match "[Toy]" anywhere in the subject.
$applied = (& git -C $Src log --oneline --fixed-strings --grep "[Toy]" | Measure-Object).Count
if ($applied -ge $Patches.Count) {
  Step "Toy patches already applied ($applied commits)"
} else {
  Step "Applying $($Patches.Count) Toy patches"
  Run git (@("-C", $Src, "-c", "user.name=toy-setup", "-c", "user.email=toy@example.invalid",
             "am", "-k", "--whitespace=nowarn") + ($Patches | ForEach-Object { $_.FullName }))
}
if ($SkipBuild) { Step "Done (-SkipBuild). Sources ready in $Src"; return }

# 3. Configure: Toy is an *experimental* target, selected with -march=toy.
Step "Configuring (targets: $Targets + Toy)"
$gen = @()
if (Get-Command ninja -ErrorAction SilentlyContinue) { $gen = @("-G", "Ninja", "-DCMAKE_BUILD_TYPE=$Config") }
Run cmake (@("-S", (Join-Path $Src "llvm"), "-B", $Build) + $gen + @(
  "-DLLVM_TARGETS_TO_BUILD=$Targets",
  "-DLLVM_EXPERIMENTAL_TARGETS_TO_BUILD=Toy",
  "-DLLVM_ENABLE_PROJECTS=",
  "-DLLVM_INCLUDE_BENCHMARKS=OFF",
  "-DLLVM_INCLUDE_EXAMPLES=OFF",
  "-DLLVM_ENABLE_ASSERTIONS=ON"))

# 4. Build only what the Toy tests need.
Step "Building llc and test tools"
# lit's LLVM config runs llvm-config to detect build features, so it must be built too.
Run cmake @("--build", $Build, "--config", $Config, "--parallel", "$Jobs",
            "--target", "llc", "FileCheck", "not", "count", "llvm-config")

# 5. Smoke test + lit.
$bin = @((Join-Path $Build "$Config\bin"), (Join-Path $Build "bin")) | Where-Object { Test-Path (Join-Path $_ "llc.exe") } | Select-Object -First 1
$llc = Join-Path $bin "llc.exe"
Step "llc -march=toy on add.ll"
& $llc -march=toy -O2 (Join-Path $Here "..\examples\add.ll") -o -
if ($LASTEXITCODE -ne 0) { throw "llc failed" }

Step "Running lit tests in llvm/test/CodeGen/Toy"
$lit = Join-Path $bin "llvm-lit.py"
if (-not (Test-Path $lit)) { $lit = Join-Path $bin "llvm-lit" }
Run python @($lit, "-v", (Join-Path $Src "llvm\test\CodeGen\Toy"))

Write-Host "`nToy backend ready. Try:" -ForegroundColor Green
Write-Host "  $llc -march=toy -O2 <file.ll> -o -"