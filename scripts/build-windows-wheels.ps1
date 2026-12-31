<#
.SYNOPSIS
  Builds pynari (or, with -Vulkan, pynari-vulkan) wheels for Windows, with
  barney (or barney-vkn) statically embedded.

.DESCRIPTION
  Windows counterpart of docker/wheels/build-linux-wheels.sh: builds one
  wheel per python version (through pyproject.toml / scikit-build-core),
  with barney's anari device(s) statically linked into the module, and
  then runs delvewheel to bundle the MSVC C++ runtime.

  Requirements on the build machine:
  - a Visual Studio (or its Build Tools) that the CUDA version supports
    as host compiler, with the C++ workload: for CUDA 12.x that is
    Visual Studio 2022, *not* 2026
  - the CUDA toolkit (its Visual Studio integration is not needed)
  - CMake >= 3.28 and ninja on PATH
  - an installed ANARI SDK >= 0.17.0 (built with
    INSTALL_CODE_GEN_SCRIPTS=ON, which barney needs to generate its
    device queries)
  - a barney source checkout, with submodules (for -Vulkan: barney-vkn)
  - the python versions to build for: from python.org (found via the
    'py' launcher), or from uv ('uv python install 3.12')

  With -Vulkan, CUDA is not needed, but these are:
  - the Vulkan SDK (found through the VULKAN_SDK environment variable,
    which its installer sets)
  - the slang compiler, slangc: the first one on PATH gets used, else the
    one that comes with the Vulkan SDK
  - CMake >= 4.0; if the installed one is older, pip downloads one

  On the CUDA version: barney's OptiX programs get embedded as PTX, which
  a driver can only load if it is at least as new as the CUDA version
  that generated it. So, the newer the CUDA used here, the newer a driver
  every user of the wheel needs.

  When uploading the wheels, please document them in WHEELS.md.

.EXAMPLE
  .\scripts\build-windows-wheels.ps1 -BarneyDir C:\src\barney -AnariDir C:\opt\anari

.EXAMPLE
  .\scripts\build-windows-wheels.ps1 -BarneyDir C:\src\barney -AnariDir C:\opt\anari -Pythons "3.9","3.10"

.EXAMPLE
  .\scripts\build-windows-wheels.ps1 -Vulkan -BarneyDir C:\src\barney-vkn -AnariDir C:\opt\anari
#>
param(
  # build 'pynari-vulkan' rather than 'pynari'; -BarneyDir then has to be
  # a checkout of barney-vkn
  [switch] $Vulkan,
  # barney source checkout to build (and embed) barney from
  [Parameter(Mandatory = $true)] [string] $BarneyDir,
  # ANARI SDK install directory; if it has several versions installed,
  # the newest one gets used
  [Parameter(Mandatory = $true)] [string] $AnariDir,
  # where the finished wheels go
  [string] $OutDir = "",
  # python versions to build for. Use quotes: powershell may otherwise
  # turn 3.10 into 3.1
  [string[]] $Pythons = @("3.9", "3.10", "3.11", "3.12", "3.13", "3.14"),
  # barney backends to embed, in the order they get tried at runtime
  # (not used with -Vulkan)
  [string] $Backends = "optix;cpu",
  # CUDA architectures to compile for (not used with -Vulkan)
  [string] $CudaArchs = "all-major",
  # CUDA toolkit version to build with (see note on drivers above;
  # not used with -Vulkan)
  [string] $CudaVersion = "12.8",
  # Visual Studio to build with, as a vswhere version range; the default
  # is Visual Studio 2022
  [string] $VsVersion = "[17.0,18.0)",
  # skip the delvewheel repair step (wheels stay in <WorkDir>\raw)
  [switch] $NoRepair,
  # build directories and unrepaired wheels; default is build-wheels, or
  # build-wheels-vulkan for -Vulkan
  [string] $WorkDir = "",
  # unused drive letter that WorkDir gets mapped to during the build
  [string] $Drive = "W:"
)

$ErrorActionPreference = "Stop"

# (wheel file names have underscores instead of dashes)
$Package = if ($Vulkan) { "pynari-vulkan" } else { "pynari" }
$WheelPattern = $Package.Replace("-", "_") + "-*.whl"

$PynariDir = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$BarneyDir = (Resolve-Path $BarneyDir).Path
$AnariDir = (Resolve-Path $AnariDir).Path
if (-not $OutDir) { $OutDir = Join-Path $PynariDir "wheelhouse" }
$DefaultWorkDir = if ($Vulkan) { "build-wheels-vulkan" } else { "build-wheels" }
if (-not $WorkDir) { $WorkDir = Join-Path $PynariDir $DefaultWorkDir }
New-Item -ItemType Directory -Force -Path $OutDir, (Join-Path $WorkDir "raw") | Out-Null
$OutDir = (Resolve-Path $OutDir).Path
$WorkDir = (Resolve-Path $WorkDir).Path

function Invoke-Checked {
  # runs a native command, and stops if it fails
  param([string] $What, [scriptblock] $Command)
  # only the exit code says whether it failed: in windows powershell,
  # anything a native command writes to stderr (like pip's notices)
  # would otherwise stop the script if its output is redirected
  $ErrorActionPreference = "Continue"
  & $Command
  if ($LASTEXITCODE -ne 0) {
    throw "$What failed (exit code $LASTEXITCODE)"
  }
}

function Find-Python {
  # full path of the python.exe for the given version, or $null
  param([string] $Version)
  # (a native command's stderr must not count as an error here)
  $ErrorActionPreference = "Continue"
  $candidates = @()
  if (Get-Command py -ErrorAction SilentlyContinue) {
    $candidates += py "-$Version" -c "import sys; print(sys.executable)" 2>$null
  }
  if (Get-Command uv -ErrorAction SilentlyContinue) {
    $candidates += uv python find $Version 2>$null
  }
  foreach ($exe in $candidates) {
    if ($exe -and (Test-Path $exe)) {
      $found = & $exe -c "import sys, pip; print('%d.%d' % sys.version_info[:2])" 2>$null
      if ($found -eq $Version) { return $exe }
    }
  }
  return $null
}

# ------------------------------------------------------------------
# fail early (rather than after an hour of compiling) on missing tools
# ------------------------------------------------------------------
# ('powershell -File' passes a list as one comma-separated string)
$Pythons = @($Pythons | ForEach-Object { $_ -split "," } | ForEach-Object { $_.Trim() })
$PythonExes = [ordered]@{}
foreach ($py in $Pythons) {
  if ($py -notmatch '^3\.\d+$') {
    throw "'$py' is not a python version like '3.12'"
  }
  if ($py -match '^3\.[1-8]$') {
    throw "python $py is not supported (if you meant ${py}0: put the version in quotes)"
  }
  $exe = Find-Python $py
  if (-not $exe) {
    throw "python $py not found, neither via 'py' nor via 'uv' (try 'uv python install $py')"
  }
  $PythonExes[$py] = $exe
}

# (only barney-vkn has vulkanite, and only barney has embree)
$NeededSubmodule = if ($Vulkan) { "vulkanite" } else { "embree" }
if (-not (Test-Path (Join-Path $BarneyDir "submodules\$NeededSubmodule\CMakeLists.txt"))) {
  throw "$BarneyDir has no submodules\${NeededSubmodule}: either this is the wrong barney for building $Package, or its submodules are missing (run 'git submodule update --init --recursive')"
}

# pass the newest ANARI SDK explicitly: an install directory may also
# still have cmake configs of older versions, which cmake may prefer
$AnariCMakeDir = Get-ChildItem (Join-Path $AnariDir "lib\cmake\anari-*") -Directory |
  Where-Object { $_.Name -match '^anari-[0-9.]+$' } |
  Sort-Object { [version]($_.Name -replace '^anari-', '') } |
  Select-Object -Last 1
if (-not $AnariCMakeDir) {
  throw "no ANARI SDK found in $AnariDir (no lib\cmake\anari-<version>)"
}

if ($Vulkan) {
  $VulkanSdk = $env:VULKAN_SDK
  if (-not $VulkanSdk -or -not (Test-Path (Join-Path $VulkanSdk "Lib\vulkan-1.lib"))) {
    throw "Vulkan SDK not found (VULKAN_SDK is '$VulkanSdk')"
  }
  $Slangc = Get-Command slangc -CommandType Application -ErrorAction SilentlyContinue |
    Select-Object -First 1 -ExpandProperty Source
  if (-not $Slangc) { $Slangc = Join-Path $VulkanSdk "Bin\slangc.exe" }
  if (-not (Test-Path $Slangc)) {
    throw "slangc not found, neither on PATH nor in the Vulkan SDK"
  }
} else {
  $CudaDir = [Environment]::GetEnvironmentVariable("CUDA_PATH_V" + $CudaVersion.Replace(".", "_"))
  if (-not $CudaDir) {
    $CudaDir = "$env:ProgramFiles\NVIDIA GPU Computing Toolkit\CUDA\v$CudaVersion"
  }
  $Nvcc = Join-Path $CudaDir "bin\nvcc.exe"
  if (-not (Test-Path $Nvcc)) {
    throw "CUDA $CudaVersion not found ($Nvcc does not exist)"
  }
}

$VsWhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (-not (Test-Path $VsWhere)) { throw "Visual Studio not found (no $VsWhere)" }
$VsDir = & $VsWhere -latest -products * -version $VsVersion `
  -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
  -property installationPath
if (-not $VsDir) {
  throw "no Visual Studio with C++ tools in version range $VsVersion found"
}

# newest MSVC runtime of *any* installed Visual Studio: it is backwards
# compatible, so also works if anari.dll was built with a newer compiler
# than the one used here
$CrtDir = & $VsWhere -all -products * -property installationPath |
  ForEach-Object { Get-ChildItem "$_\VC\Redist\MSVC\*\x64\Microsoft.VC*.CRT" -Directory -ErrorAction SilentlyContinue } |
  Where-Object { $_.Parent.Parent.Name -match '^[0-9.]+$' } |
  Sort-Object { [version]$_.Parent.Parent.Name } |
  Select-Object -Last 1
if (-not $CrtDir -and -not $NoRepair) {
  throw "no MSVC runtime redistributable found in any Visual Studio"
}

$Drive = $Drive.TrimEnd("\", ":") + ":"
if (Test-Path "$Drive\") {
  throw "drive $Drive is in use; pass an unused one with -Drive, or, if it is left over from an earlier run, remove it with 'subst $Drive /d'"
}

# ------------------------------------------------------------------
# the actual build
# ------------------------------------------------------------------
$SavedEnv = @{}
Get-ChildItem Env: | ForEach-Object { $SavedEnv[$_.Name] = $_.Value }
$Links = @{ pynari = $PynariDir; barney = $BarneyDir }
try {
  # cl.exe cannot handle paths over 260 characters, and some of embree's
  # object files already use ~170 of those below the build directory. So
  # run the build from its own drive letter, with the sources linked in.
  # Always using the same letter keeps the cmake caches valid.
  Invoke-Checked "mapping drive $Drive" { subst $Drive $WorkDir }
  foreach ($name in $Links.Keys) {
    $link = Join-Path $WorkDir $name
    if (Test-Path $link) { [IO.Directory]::Delete($link, $false) }
    New-Item -ItemType Junction -Path $link -Target $Links[$name] | Out-Null
  }

  # compiler environment for the selected Visual Studio and CUDA
  $vcvars = Join-Path $VsDir "VC\Auxiliary\Build\vcvars64.bat"
  foreach ($line in (cmd.exe /s /c "`"$vcvars`" >nul && set")) {
    if ($line -match '^([^=]+)=(.*)$') {
      [Environment]::SetEnvironmentVariable($Matches[1], $Matches[2])
    }
  }
  if (-not $Vulkan) {
    $env:PATH = "$CudaDir\bin;$env:PATH"
    $env:CUDA_PATH = $CudaDir
    $env:CUDACXX = $Nvcc
  }
  $env:CMAKE_GENERATOR = "Ninja"
  foreach ($tool in @("cl", "cmake", "ninja")) {
    if (-not (Get-Command $tool -ErrorAction SilentlyContinue)) {
      throw "'$tool' not found on PATH"
    }
  }

  Write-Host "package:       $Package"
  if ($Vulkan) {
    Write-Host "Vulkan SDK:    $VulkanSdk"
    Write-Host "slangc:        $Slangc"
  } else {
    Write-Host "CUDA:          $CudaDir"
  }
  Write-Host "Visual Studio: $VsDir"
  Write-Host "ANARI SDK:     $AnariCMakeDir"
  Write-Host "barney:        $BarneyDir"
  foreach ($py in $PythonExes.Keys) { Write-Host "python ${py}:   $($PythonExes[$py])" }

  if ($Vulkan) {
    # 'pynari-vulkan' gets built from a copy of the sources that has the
    # package's name changed
    $Source = "$Drive\pynari-vulkan-src"
    $AnyPython = @($PythonExes.Values)[-1]
    Invoke-Checked "creating the pynari-vulkan sources" {
      & $AnyPython (Join-Path $PSScriptRoot "make-vulkan-source.py") `
        (Join-Path $WorkDir "pynari-vulkan-src")
    }
    $PackageArgs = @(
      "-Ccmake.define.PYNARI_EMBED_BARNEY_BACKENDS=vulkan",
      "-Ccmake.define.PYNARI_ENABLE_CUDA=OFF",
      "-Ccmake.define.CMAKE_SLANG_COMPILER=$($Slangc.Replace('\', '/'))")
  } else {
    $Source = "$Drive\pynari"
    $PackageArgs = @(
      "-Ccmake.define.PYNARI_EMBED_BARNEY_BACKENDS=$Backends",
      "-Ccmake.define.CMAKE_CUDA_ARCHITECTURES=$CudaArchs")

    # cmake only says "no CUDA compiler found" if nvcc rejects the host
    # compiler, so check that separately to get to see the actual error
    Set-Content "$Drive\cuda-check.cu" "__global__ void kernel() {}" -Encoding Ascii
    Invoke-Checked "compiling a CUDA test program (is this Visual Studio supported by CUDA ${CudaVersion}?)" {
      & $Nvcc -c "$Drive\cuda-check.cu" -o "$Drive\cuda-check.obj"
    }
    Remove-Item "$Drive\cuda-check.*"
  }

  # don't pick up wheels from earlier runs
  Remove-Item "$Drive\raw\$WheelPattern"
  foreach ($py in $PythonExes.Keys) {
    Write-Host "=== building $Package wheel for python $py ===" -ForegroundColor Green
    Invoke-Checked "building the wheel for python $py" {
      & $PythonExes[$py] -m pip wheel $Source `
        --no-deps -w "$Drive\raw" `
        "-Cbuild-dir=$Drive\build\{wheel_tag}" `
        "-Ccmake.define.anari_DIR=$($AnariCMakeDir.FullName.Replace('\', '/'))" `
        "-Ccmake.define.PYNARI_EMBED_BARNEY=ON" `
        "-Ccmake.define.PYNARI_BARNEY_SOURCE_DIR=$Drive/barney" `
        @PackageArgs
    }
  }

  if ($NoRepair) {
    Write-Host "skipping repair; wheels are in $WorkDir\raw"
    return
  }

  # delvewheel bundles the DLLs the module depends on, which are those of
  # the MSVC C++ runtime (python only comes with the C runtime). anari.dll
  # already is in the wheel, right next to the module, so must not be
  # added a second time - but does need the runtime, too, which is what
  # --analyze-existing is for. nvcuda.dll comes with the user's nvidia
  # driver, and vulkan-1.dll (the vulkan loader) with any graphics
  # driver, so these must never be bundled.
  Write-Host "=== repairing wheels ===" -ForegroundColor Green
  $ToolVenv = "$Drive\delvewheel-venv"
  $ToolPython = "$ToolVenv\Scripts\python.exe"
  if (-not (Test-Path $ToolPython)) {
    $NewestPython = @($PythonExes.Values)[-1]
    Invoke-Checked "creating a venv for delvewheel" {
      & $NewestPython -m venv $ToolVenv
    }
  }
  Invoke-Checked "installing delvewheel" {
    & $ToolPython -m pip install --quiet --upgrade delvewheel
  }
  foreach ($whl in Get-ChildItem "$Drive\raw\$WheelPattern") {
    Invoke-Checked "repairing $($whl.Name)" {
      & $ToolPython -m delvewheel repair `
        --analyze-existing `
        --exclude "anari.dll;nvcuda.dll;vulkan-1.dll" `
        --add-path $CrtDir.FullName `
        -w $OutDir $whl.FullName
    }
  }
  Get-ChildItem $OutDir
} finally {
  foreach ($name in $Links.Keys) {
    # (this only removes the link, not what it points to)
    $link = Join-Path $WorkDir $name
    if (Test-Path $link) { [IO.Directory]::Delete($link, $false) }
  }
  if (Test-Path "$Drive\") { subst $Drive /d }
  # don't leave the compiler environment behind in the calling shell
  foreach ($name in @(Get-ChildItem Env: | ForEach-Object { $_.Name })) {
    if (-not $SavedEnv.ContainsKey($name)) { Remove-Item "Env:$name" }
  }
  foreach ($name in $SavedEnv.Keys) {
    [Environment]::SetEnvironmentVariable($name, $SavedEnv[$name])
  }
}
