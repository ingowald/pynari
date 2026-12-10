<#
.SYNOPSIS
  Builds pynari wheels for Windows, with barney statically embedded.

.DESCRIPTION
  Windows counterpart of docker/wheels/build-linux-wheels.sh: builds one
  wheel per python version (through pyproject.toml / scikit-build-core),
  with barney's anari device(s) statically linked into the module, and
  then runs delvewheel to bundle any DLLs the wheel needs.

  Requirements on the build machine:
  - Visual Studio 2022 (or its Build Tools) with the C++ workload
  - CUDA toolkit, including its Visual Studio integration (the CUDA
    installer adds that if Visual Studio was installed first)
  - CMake >= 3.28 on PATH
  - an installed ANARI SDK 0.17.0 (built with INSTALL_CODE_GEN_SCRIPTS=ON,
    which barney needs to generate its device queries)
  - a barney source checkout, with submodules
  - the python versions to build for, via the 'py' launcher (python.org
    installers)

  Note barney gets built from (and its embree submodule writes generated
  files into) the given barney checkout.

.EXAMPLE
  .\scripts\build-windows-wheels.ps1 -BarneyDir C:\src\barney -AnariDir C:\opt\anari

.EXAMPLE
  .\scripts\build-windows-wheels.ps1 -BarneyDir C:\src\barney -AnariDir C:\opt\anari -Pythons 3.12
#>
param(
  # barney source checkout to build (and embed) barney from
  [Parameter(Mandatory = $true)] [string] $BarneyDir,
  # ANARI SDK install directory (used as CMAKE_PREFIX_PATH)
  [Parameter(Mandatory = $true)] [string] $AnariDir,
  # where the finished wheels go
  [string] $OutDir = "",
  # python versions to build for (as understood by 'py -<version>')
  [string[]] $Pythons = @("3.11", "3.12", "3.13", "3.14"),
  # barney backends to embed, in the order they get tried at runtime
  [string] $Backends = "optix;cpu",
  # CUDA architectures to compile for
  [string] $CudaArchs = "all-major",
  # skip the delvewheel repair step (wheels stay in <WorkDir>\raw)
  [switch] $NoRepair,
  # build directories and unrepaired wheels
  [string] $WorkDir = ""
)

$ErrorActionPreference = "Stop"

$PynariDir = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$BarneyDir = (Resolve-Path $BarneyDir).Path
$AnariDir = (Resolve-Path $AnariDir).Path
if (-not $OutDir) { $OutDir = Join-Path $PynariDir "wheelhouse" }
if (-not $WorkDir) { $WorkDir = Join-Path $PynariDir "build-wheels" }
$RawDir = Join-Path $WorkDir "raw"
New-Item -ItemType Directory -Force -Path $OutDir, $RawDir | Out-Null

function Invoke-Checked {
  # runs a native command, and stops if it fails
  param([string] $What, [scriptblock] $Command)
  & $Command
  if ($LASTEXITCODE -ne 0) {
    throw "$What failed (exit code $LASTEXITCODE)"
  }
}

# fail early (rather than after an hour of compiling) on missing tools
foreach ($tool in @("cmake", "py")) {
  if (-not (Get-Command $tool -ErrorAction SilentlyContinue)) {
    throw "'$tool' not found on PATH"
  }
}
if (-not $env:CUDA_PATH) {
  throw "CUDA_PATH is not set - is the CUDA toolkit installed?"
}
foreach ($py in $Pythons) {
  Invoke-Checked "checking for python $py" { py "-$py" -c "import sys" }
}

foreach ($py in $Pythons) {
  Write-Host "=== building wheel for python $py ===" -ForegroundColor Green
  Invoke-Checked "building the wheel for python $py" {
    py "-$py" -m pip wheel $PynariDir `
      --no-deps -w $RawDir `
      "-Cbuild-dir=$WorkDir\build\{wheel_tag}" `
      "-Ccmake.define.CMAKE_PREFIX_PATH=$AnariDir" `
      "-Ccmake.define.PYNARI_EMBED_BARNEY=ON" `
      "-Ccmake.define.PYNARI_BARNEY_SOURCE_DIR=$BarneyDir" `
      "-Ccmake.define.PYNARI_EMBED_BARNEY_BACKENDS=$Backends" `
      "-Ccmake.define.CMAKE_CUDA_ARCHITECTURES=$CudaArchs"
  }
}

if ($NoRepair) {
  Write-Host "skipping repair; wheels are in $RawDir"
  exit 0
}

# delvewheel bundles the DLLs the module depends on (eg, anari.dll)
# into the wheel. nvcuda.dll comes with the user's nvidia driver, and
# must never be bundled.
Write-Host "=== repairing wheels ===" -ForegroundColor Green
$ToolPython = $Pythons[0]
Invoke-Checked "installing delvewheel" {
  py "-$ToolPython" -m pip install --upgrade delvewheel
}
foreach ($whl in Get-ChildItem (Join-Path $RawDir "pynari-*.whl")) {
  Invoke-Checked "repairing $($whl.Name)" {
    py "-$ToolPython" -m delvewheel repair `
      --add-path "$AnariDir\bin" `
      --exclude nvcuda.dll `
      -w $OutDir $whl.FullName
  }
}
Get-ChildItem $OutDir
