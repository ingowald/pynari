# What the PyPI wheels were built from

For each `pynari` and `pynari-vulkan` release on PyPI, this file records
the exact sources and tools its wheels were built with. When uploading
new wheels, please add them here.

By default, the 1.5.1, 1.5.2, 1.6.0, and 1.7.0 wheels embed these versions of barney:

| Package         | Embedded renderer | Sources | Backends |
|-----------------|-------------------|---------|----------|
| `pynari`        | barney 1.5.0      | https://github.com/ingowald/barney, branch `iw/pynari-wheels` (before 1.6.0: `iw/kill-multi-rtc`) | `optix;cpu` |
| `pynari`, macOS | barney-metal (barney 1.5.0) | https://github.com/ingowald/barney-metal, branch `main` (before 1.6.0: branch `iw/metal` of ingowald/barney) | `metal;cpu` |
| `pynari-vulkan` | barney-vkn 1.5.0  | https://github.com/vulkanite/barney-vkn, branch `main` | `vulkan` |

(The first row is for linux and windows; there are no macOS wheels for 1.5.1.)

## Building 1.6.0: what to do

1.6.0 is the first version that has both packages for all platforms: `pynari`
for linux, windows, and macOS, and `pynari-vulkan` for linux and windows.

New since 1.5.1 on linux and windows: `pynari` gets barney's fixes for
spheres, cylinders, cones, and transfer functions (barney `1f728a9`), which
`pynari-vulkan` and the macOS wheels already had. New since 1.5.2 on macOS:
barney-metal no longer guesses which addresses are on the GPU.
New for all: `newLibrary()` and library objects, and an error when asking the
embedded barney for a device subtype it does not have (eg, 'mpi').

Status: all 30 wheels are released on PyPI, see the "1.6.0" entry below (and
"1.7.0" for the version after that).
What follows also applies to later versions.

Before building:

- **Use the same pynari commit for all wheels** of both packages. PyPI does
  not allow replacing a file once it is uploaded.
- **Sources:** pynari `main`, and one barney for each kind of wheel:

  | Wheels | Barney |
  |---|---|
  | `pynari`, linux and windows | https://github.com/ingowald/barney, `iw/pynari-wheels`, `1f728a9` or later |
  | `pynari`, macOS | https://github.com/ingowald/barney-metal, `main`, `16ce611` or later |
  | `pynari-vulkan` | https://github.com/vulkanite/barney-vkn, `main`, `2b126ed` or later |

  (Barney's old `iw/vulkan` branch is obsolete; barney-vkn replaces it.) Clone all
  of them with `--recurse-submodules`. All should be clean checkouts of pushed
  commits: the build scripts use whatever is on disk, including uncommitted
  changes.
- **CUDA 12.8 for linux, too** (see the note on CUDA versions under
  1.4.2). `docker/wheels/Dockerfile` already says
  `CUDA_VERSION=12-8`.
- **Tag:** don't tag a new version right away, so that problems found while
  building can still be fixed. Once the wheels work, check with Ingo, tag
  the commit they were built from, and use that same commit for all
  wheels of both packages.
- **ANARI SDK for windows:** build and install ANARI-SDK commit
  `e0e371d1198dc5e00b704a6556cf9ade34c72bf6` (the one the linux wheels
  use), with the same cmake options as in `docker/wheels/Dockerfile`; in
  particular, `INSTALL_CODE_GEN_SCRIPTS=ON` and `BUILD_SHARED_LIBS=ON`.
  The linux builds do this by themselves.
- **For `pynari-vulkan` on windows:** install the Vulkan SDK (1.4.341 is
  what the linux wheels use), and slang 2026.1.1, which is what
  barney-vkn's device code was developed with
  (https://github.com/shader-slang/slang/releases). Put that slangc on
  PATH before the Vulkan SDK's own, which may be another version; the
  script prints which one it uses. Older ones fail with "unknown
  command-line option '-fvk-use-c-layout'". CUDA is not needed.

Building:

- Linux: `docker/wheels/build-linux-wheels.sh <barney-dir>`. This builds
  python 3.9-3.14 by default; set, e.g., `PYTHONS="cp312-cp312"` for
  fewer (3.9 and 3.10 are untested on linux).
- Linux, `pynari-vulkan`:
  `docker/wheels/build-linux-wheels.sh --vulkan <barney-vkn-dir>`. This
  does not need CUDA, and uses its own work directory
  (`build-wheels-vulkan/`).
- Windows: `scripts/build-windows-wheels.ps1 -BarneyDir <dir> -AnariDir <dir>`;
  this also builds 3.9-3.14. Try a single version first (`-Pythons "3.12"`).
- Windows, `pynari-vulkan`:
  `scripts/build-windows-wheels.ps1 -Vulkan -BarneyDir <barney-vkn-dir> -AnariDir <dir>`.
  This uses `build-wheels-vulkan/`, too.
- macOS (on a Mac with Apple Silicon): `scripts/build-macos-wheels.sh
  <barney-metal-dir>`, where that is a checkout of barney-metal. This requires Xcode with its Metal toolchain (`xcodebuild
  -downloadComponent MetalToolchain`), `slangc`, cmake, ninja, and uv; it
  builds the ANARI SDK by itself. The wheels are for macOS 15 and newer, and
  need no repairing.
- Start with empty work directories (`build-wheels/`) and output
  directory (`wheelhouse/`). Both are kept across runs, and build
  directories configured with another CUDA version should not be reused.
  Save any wheels that are still needed first.
- `PYNARI_EMBREE_AVX2` (default ON) controls the AVX2 kernels. It turns
  on `EMBREE_ISA_AVX` as well, and has to: with only `EMBREE_ISA_AVX2`,
  the linux module builds, but fails to import with undefined
  `embree::CurveNi<8>` symbols. Should the AVX2 kernels not build with
  MSVC, `$env:CMAKE_ARGS = "-DPYNARI_EMBREE_AVX2=OFF"` before running the
  windows script turns them off; use an empty work directory then, and
  note it here.
- The linux trial wheels were about 19.5 MB each (12.4 MB without AVX2).
- On linux, `JOBS=5` (or similar) limits the number of parallel compile
  jobs. With one per core, embree needed more than the 7 GB of memory that
  WSL had, and the compiler got killed.

Building the macOS wheels over ssh, from another machine (Ingo has the
host name; ssh keys have to be set up already):

- Run this first in every ssh command. Commands that get run through ssh do not
  read `~/.zshrc`, so `cmake`, `ninja`, `slangc`, and `uv` are not found
  otherwise:

  ```sh
  export PATH=$HOME/.local/bin:$PATH
  ```
- Use a new, empty directory with fresh clones, and leave existing
  checkouts on that machine alone. Check out the same pynari commit as for all
  other wheels of this version:

  ```sh
  mkdir ~/pynari-wheels-1.6.0 && cd ~/pynari-wheels-1.6.0
  git clone --recurse-submodules https://github.com/ingowald/pynari
  git clone --recurse-submodules https://github.com/ingowald/barney-metal
  git -C pynari checkout <commit>
  ```
- Build in the background, so that a dropped connection does not stop it.
  `caffeinate` keeps the Mac awake until the build is done:

  ```sh
  nohup caffeinate -i pynari/scripts/build-macos-wheels.sh barney-metal \
    > build.log 2>&1 < /dev/null &
  ```

  It is done once that process has ended. Then `build.log` has to end with a
  list of six wheels, which are in `pynari/wheelhouse/`. To try a single
  version first, put `PYTHONS=3.12` before `nohup`.
- Test each wheel there as described below, in its own environment, which also
  works over ssh, including Metal (tested while the user was logged in on
  the Mac itself). Use the same kind of python that the wheels were built with:

  ```sh
  uv venv --python 3.12 --managed-python test-3.12
  uv pip install --python test-3.12/bin/python \
    pynari/wheelhouse/pynari-*-cp312-*.whl matplotlib pillow
  env -u ANARI_LIBRARY PYNARI_DBG=1 test-3.12/bin/python \
    pynari/samples/sample04.py -o out-3.12.png
  ```

  If this prints `backend 'cpu'` instead of `backend 'metal'`, ask Ingo
  before uploading anything.
- If the Mac cannot be reached, it may be asleep. Ask Ingo to wake it up.
- Ask Ingo before uploading to PyPI, or tagging.

Testing, before uploading:

- Never install `pynari` and `pynari-vulkan` into the same environment.
- Every `pynari` wheel, without a GPU: install it into a clean environment (for
  linux, a plain `python:3.X-slim` container) together with `matplotlib`
  and `pillow`, run `samples/sample04.py -o out.png`, and look at the
  image. This has to fall back to the cpu backend, with a warning that
  the optix backend is not used.
- At least one `pynari` wheel per platform, with a GPU: run the same sample with
  the environment variable `PYNARI_DBG=1`, and check that it prints
  `created embedded barney device (backend 'optix')`. Without checking
  this, a wheel that cannot use OptiX just falls back to the cpu
  backend, and looks like it works.
- Every macOS wheel: the same two tests. With a GPU this has to print
  `backend 'metal'`. To test the fallback to the cpu backend, hide the GPU:
  `sandbox-exec -p '(version 1)(allow default)(deny iokit-open)' python
  samples/sample04.py -o out.png`.
- Every `pynari-vulkan` wheel: the same, but on a machine with a GPU that
  supports hardware ray tracing, as there is no cpu fallback. This has to
  print `created embedded barney device (backend 'vulkan')`. Also check
  that the wheel does not contain `vulkan-1.dll` (or `libvulkan.so`).
- Make sure `ANARI_LIBRARY` is not set in any of these tests; if it is, pynari
  loads that library instead of the embedded barney.

After uploading: record commits, toolchain, and SHA-256 sums here.

## 1.7.0

Updates barney to its `iw/next-main` branch: among others, faster traversal
and smaller hits, a region of interest (`roi`) for spatial fields, and only
an HDRI light's `visible` parameter now decides if primary rays see it. New
in pynari: `Frame.get()` supports depth, ID, and normal channels.

Sources, for all wheels:

| Project      | Branch              | Commit                                     |
|--------------|---------------------|--------------------------------------------|
| pynari       | `iw/release-1.7.0`  | `762835425db2cc7d3b8abf47a641ebf782d3de19` |
| barney (`pynari`, linux and windows) | `iw/next-main` | `b6532bb462e48116a94528bb29b8f7ddbf439565` |
| barney-metal (`pynari`, macOS) | `iw/port-next-main` | `f5da611a587b739df1d89ffa0efeaf25f4ae77a1` |
| barney-vkn (`pynari-vulkan`) | `iw/port-next-main` | `a670514f274eb612a4f744daf2dba2fcc8aa9bf3` |
| ANARI-SDK    | `next_release`      | `e0e371d1198dc5e00b704a6556cf9ade34c72bf6` |

(The windows and macOS wheels were built with pynari `7c58f72`, which only
differs in `scripts/build-windows-wheels.ps1`.)

barney-vkn `a670514` fixes a bug that the 1.6.0 `pynari-vulkan` wheels for
linux (and probably older ones) have, too: on NVIDIA GPUs, python often crashed ("double free or
corruption") or hung when it exited soon after its first render. This
happened while the driver was still optimizing new shaders in the
background, so mostly when its shader cache was empty. To test for this, run
a sample several times with `__GL_SHADER_DISK_CACHE_PATH` set to a new, empty
directory, and check python's exit code.

### Windows (`win_amd64`)

Same tools as for 1.5.1. Every wheel was tested with `samples/sample04.py`
on an RTX 4050: `pynari` with both optix and (GPU hidden, with
`CUDA_VISIBLE_DEVICES=-1`) cpu backend, `pynari-vulkan` with both a filled
and an empty shader cache.

| Wheel | SHA-256 |
|---|---|
| `pynari-1.7.0-cp39-cp39-win_amd64.whl` | `05f6dd7ed1e9fd7d897ec62cc138dcfb9a8b8c5e440caa01804fe2adc13b8669` |
| `pynari-1.7.0-cp310-cp310-win_amd64.whl` | `b0e04106b2fb3834c14ed98ba722107d5b37d30ffc252b4628ffacdb8b30511e` |
| `pynari-1.7.0-cp311-cp311-win_amd64.whl` | `379a3e2669d809048d111e69ac6d88c6157f4f77affbd2e947cc57329e134822` |
| `pynari-1.7.0-cp312-cp312-win_amd64.whl` | `2401f8bfb6e1d228b379a9c6a5b1ff0ad731edb1a270daad7bab9ddd2e78b223` |
| `pynari-1.7.0-cp313-cp313-win_amd64.whl` | `1cc191f1ef026e6e7e7d1051fe4b2d618b190ee3c237948a5ddad6666eb3dc2c` |
| `pynari-1.7.0-cp314-cp314-win_amd64.whl` | `c636d5d0722a51269563a09177d597dad2fae5d90c193094912b401784fa99f4` |

| Wheel | SHA-256 |
|---|---|
| `pynari_vulkan-1.7.0-cp39-cp39-win_amd64.whl` | `00d84b63fbf3ef5b07dd3fdba8daebf2716abd9b3d9bd6b438c43ad622625719` |
| `pynari_vulkan-1.7.0-cp310-cp310-win_amd64.whl` | `60e7405df6bade049ae52f94f889772109057909747111db1687d7a5b5074fc2` |
| `pynari_vulkan-1.7.0-cp311-cp311-win_amd64.whl` | `128158b8e889ccdf1c14e8ed497ceeba358c7af77ddcbf9d1cbc18b883763cbf` |
| `pynari_vulkan-1.7.0-cp312-cp312-win_amd64.whl` | `e69d25f905bdaf3134637fb557a3c62937b4d1d3070565ce0d83e93f3c8265b7` |
| `pynari_vulkan-1.7.0-cp313-cp313-win_amd64.whl` | `4f5f03f6a82909fd08ae4094c5c08437f569766138d5b0fc57c58f38405c324e` |
| `pynari_vulkan-1.7.0-cp314-cp314-win_amd64.whl` | `fff7d7c6591835f27b5e9b00ebc95b2ce1e6a189b1fb3bd031cbbeb9792d4cc2` |

### Linux (`manylinux_2_28_x86_64`)

Built in docker, with the same tools as for 1.5.1 (`pynari`) and 1.5.2
(`pynari-vulkan`).

- `pynari`: every wheel was tested with `samples/sample04.py` on the cpu
  backend, in `python:3.X-slim` containers. Only the python 3.14 one was tested
  with optix, with five samples on an RTX 5070 (driver 620.70.10).
- `pynari-vulkan`: every wheel was tested with `samples/sample04.py` on an
  RTX 5070 (driver 620.70.10), an Intel Arc A770, and an AMD RX 7900 GRE (both
  with Mesa), always with an empty shader cache; the python 3.14 one with four
  more samples.

| Wheel | SHA-256 |
|---|---|
| `pynari-1.7.0-cp39-cp39-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `3dc731f149347f7232e15933bbdff4f23412e76ec11acb2de78963f658353e9a` |
| `pynari-1.7.0-cp310-cp310-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `4690d8b67d568edb0ccb876a3dc442a130a1aeddb1b27e4a92e5545217b2a405` |
| `pynari-1.7.0-cp311-cp311-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `28e45d026f5a4eab347d164ede0af3ca3a2c473bb5cb2952497ad17258234f53` |
| `pynari-1.7.0-cp312-cp312-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `9d5d05b79571503436f1156126dbbbf2678a29ba6c8fe275e0a7af69dd9e4dd0` |
| `pynari-1.7.0-cp313-cp313-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `123787bb540204350e2c56cdbc8e80ad811fda3e2b12df7d4b221bec54db0794` |
| `pynari-1.7.0-cp314-cp314-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `14c899b69808a9f853528cf0d43e14657e60ec1a4973ab293abced4ab684e3eb` |

| Wheel | SHA-256 |
|---|---|
| `pynari_vulkan-1.7.0-cp39-cp39-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `7c9a3ce2087c07fe95e9915639ce669c92b167fcc7ce33b28232a95393a3a7a1` |
| `pynari_vulkan-1.7.0-cp310-cp310-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `08d4abc027d1ca6eaa715a19a7990a3f3ad43b24f18a591104d22fd921de35c5` |
| `pynari_vulkan-1.7.0-cp311-cp311-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `1cbe34debf4e7870fb2af3ff3353a0cba75f4ccb9b495d5d006d747cbc13d15e` |
| `pynari_vulkan-1.7.0-cp312-cp312-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `c9d331865ef675c4b902a796bbb967013203f2b1924031b23f0ee48255905e32` |
| `pynari_vulkan-1.7.0-cp313-cp313-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `af52cedfe13aa52548566e43fd0e2c7cc016791abb4a9eab67d3ad0bfa7e735f` |
| `pynari_vulkan-1.7.0-cp314-cp314-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `11b2427a9ba99934c8c285b1a3031fe7b4bc45e39a87321ddd747ffa12d06ce4` |

### macOS (`macosx_15_0_arm64`), `pynari`

- Xcode 27.3, slang 2026.24

Every wheel was tested on an Apple M5 with macOS 26.6, with both metal and
(GPU hidden) cpu backend. *Not* tested: any other Mac, and macOS 15.

| Wheel | SHA-256 |
|---|---|
| `pynari-1.7.0-cp39-cp39-macosx_15_0_arm64.whl` | `e8d24408744422d9957b45247c84ae4e95a1486557361f352feea5d0c5bbfa2b` |
| `pynari-1.7.0-cp310-cp310-macosx_15_0_arm64.whl` | `57f24fd9d66392e1bc03646cefe8855c8c994fedffe34809e9ec5af65e615bd8` |
| `pynari-1.7.0-cp311-cp311-macosx_15_0_arm64.whl` | `93bb8c7883b15e09a909aa87ffb67eeee471ce13a393f82c891362591b73c1cd` |
| `pynari-1.7.0-cp312-cp312-macosx_15_0_arm64.whl` | `2fd954af2b61c6a2f855e04309448e036bc86c1a3feebb8c30843c36132625b2` |
| `pynari-1.7.0-cp313-cp313-macosx_15_0_arm64.whl` | `2be0ec176dd16dde38d77ea8f5416d5474b7cbe0599eaf700452c1c1de47eaa8` |
| `pynari-1.7.0-cp314-cp314-macosx_15_0_arm64.whl` | `611326c463e720bdff01e4bbf463ce1f4ee45d4b79e446056623cedc1bfda668` |

## 1.6.0

The first version with both packages for all platforms: `pynari` for linux,
windows, and macOS, and `pynari-vulkan` for linux and windows.

Sources, for all wheels:

| Project      | Branch              | Commit                                     |
|--------------|---------------------|--------------------------------------------|
| pynari       | `main`              | `9d9d06a59fb8b87d2f058c01666cdbda9b33a39f` |
| barney (`pynari`, linux and windows) | `iw/pynari-wheels` | `1f728a9c4db2c82a30214f0d20fd119c81e53707` |
| barney-metal (`pynari`, macOS) | `main` | `629f0337c152ac92eb241b1f34c719e45d580d40` |
| barney-vkn (`pynari-vulkan`) | `main` | `cfd7b6d54cc9631ec3032fb8c23bc5d58028b5e6` |
| ANARI-SDK    | `next_release`      | `e0e371d1198dc5e00b704a6556cf9ade34c72bf6` |

Every wheel was tested with `samples/sample01.py` and `samples/sample04.py`
on the GPUs listed below, and every `pynari` wheel also with `sample04.py`
on the cpu backend, with no usable GPU. For linux and windows, the python
3.12 wheels were tested with six more samples.

### Windows (`win_amd64`)

Same tools as for 1.5.1. Tested on an RTX 4050.

| Wheel | SHA-256 |
|---|---|
| `pynari-1.6.0-cp39-cp39-win_amd64.whl` | `cd7305e8cd362b85bc7f57e78b15f13e5c75f560d7f44c9cbc367b2dab22a90c` |
| `pynari-1.6.0-cp310-cp310-win_amd64.whl` | `323a6bf43c2d4e831a0678f68116bb613eae329c2b9e1cb4441b5097931aa2c1` |
| `pynari-1.6.0-cp311-cp311-win_amd64.whl` | `e78f44f0ee5c23267f2f4746aba432b9868618d0b2de8bc1c6b34c7ad575ac3d` |
| `pynari-1.6.0-cp312-cp312-win_amd64.whl` | `7f702523bc00e21a53ae11205f46736649478c754ca735fbc1419945fec03350` |
| `pynari-1.6.0-cp313-cp313-win_amd64.whl` | `2af37e61055883dd053d0cb99aee8caacc0ee8087b2e7ca02719ebd218d62581` |
| `pynari-1.6.0-cp314-cp314-win_amd64.whl` | `4f812bb355680ed5f4eb7d7e4a90c8a6d03f4f894848cc2b34bf87f2df4c9bc0` |

| Wheel | SHA-256 |
|---|---|
| `pynari_vulkan-1.6.0-cp39-cp39-win_amd64.whl` | `bed973163c8d463b6d0c993aac95ba84cd7782afecb07bed87a85fe091d0db89` |
| `pynari_vulkan-1.6.0-cp310-cp310-win_amd64.whl` | `faf65032571e5a3860f580dfce90cb723aab243e428ae7a24aed3d99b0fd866d` |
| `pynari_vulkan-1.6.0-cp311-cp311-win_amd64.whl` | `eda4270d35b2a42dbcc8d2588d9f7c6c1b790d10e935244c191fdf6fb6c58452` |
| `pynari_vulkan-1.6.0-cp312-cp312-win_amd64.whl` | `66defd93efd8fdf2b1836b5c61e66697243044ab92f5902ee6949985302bd541` |
| `pynari_vulkan-1.6.0-cp313-cp313-win_amd64.whl` | `fefec475e774c131104e8ec64855c34c5b570bd8c7b691363e941a46cd5e6b2c` |
| `pynari_vulkan-1.6.0-cp314-cp314-win_amd64.whl` | `e1c94052a8998770ec1f6a77e70b85fff905799edf0b424f8ec6a044dcf8fd2d` |

### Linux (`manylinux_2_28_x86_64`)

Built in docker, with the same tools as for 1.5.1 (`pynari`) and 1.5.2
(`pynari-vulkan`). Tested on a Quadro RTX 8000 (driver 610.57.04);
`pynari-vulkan` also on an Intel Arc A770 (Mesa 26.2.4).

| Wheel | SHA-256 |
|---|---|
| `pynari-1.6.0-cp39-cp39-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `65b96ed9f6e21b3f49f97db5539affb576504d59c6c1caed21b9a4521bf0ad3b` |
| `pynari-1.6.0-cp310-cp310-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `9ea00452a4192c4f88f515e9abce5056b46d339efc7680ba8a1d1eed4a028087` |
| `pynari-1.6.0-cp311-cp311-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `425c14bdfe6eedfe97cf265775f610a03ef5b6027374b64367d36c226a42913a` |
| `pynari-1.6.0-cp312-cp312-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `afc6fec5771eeb2440868fc678684b084d1164fd42f4aee36bf08e067b5cd084` |
| `pynari-1.6.0-cp313-cp313-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `f91c2d139ae46e9e85eeac1a4296c36f44114fbfa02bcfa2fc658357f88dca96` |
| `pynari-1.6.0-cp314-cp314-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `f3a8ba371b80a3ea4ee443d1c827639cf8a427bb5cf3dba25ec12f5cb1e496bd` |

| Wheel | SHA-256 |
|---|---|
| `pynari_vulkan-1.6.0-cp39-cp39-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `f609c8dac997cdb1b20c0ef7566e206ecbed766f80aba17fdc062512a3cd3578` |
| `pynari_vulkan-1.6.0-cp310-cp310-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `346aaa93b186bc290c4494065556cab1b0d52a07d83d2adb896b73f163d0a612` |
| `pynari_vulkan-1.6.0-cp311-cp311-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `8e3d4b034eba438feaaa3579299b3c409c9add0f5372913e648f23711015586f` |
| `pynari_vulkan-1.6.0-cp312-cp312-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `309075be5f4bd055ad9435bfb3c869aafa185f384b13e6a33fb73d35828764e7` |
| `pynari_vulkan-1.6.0-cp313-cp313-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `91e9e0754044f59761c5ac69dd0b7893660462ea68cd0c77102c9417d6baca72` |
| `pynari_vulkan-1.6.0-cp314-cp314-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `a8339b7aefc31e794b1825a2381d9587a3d1b70fea7ef70f67df80455c4aefaf` |

### macOS (`macosx_15_0_arm64`), `pynari`

- Xcode 27.2, slang 2026.24

Tested on an Apple M5 with macOS 26.6. *Not* tested: any other Mac, and
macOS 15.

| Wheel | SHA-256 |
|---|---|
| `pynari-1.6.0-cp39-cp39-macosx_15_0_arm64.whl` | `223e7911f7658c627d08bf78d5a59aee3db52360f9a6f7656791ecff6e11b843` |
| `pynari-1.6.0-cp310-cp310-macosx_15_0_arm64.whl` | `82126ecca4a7849856b065ce9b9fd7856f8896075a879943a0f6c90aa6426324` |
| `pynari-1.6.0-cp311-cp311-macosx_15_0_arm64.whl` | `f7f201267cb8d250596d63f23e343f49735633cbb54b43176fedfe7b0c80f5e0` |
| `pynari-1.6.0-cp312-cp312-macosx_15_0_arm64.whl` | `7f7514f9e21a8339e77e390ae550b725cb5098fbb2a4a02ee645800254b8196e` |
| `pynari-1.6.0-cp313-cp313-macosx_15_0_arm64.whl` | `0aee890820ba59269ea7c7f0e9a16a508fc942a3a7991f741e4b32103d5705d9` |
| `pynari-1.6.0-cp314-cp314-macosx_15_0_arm64.whl` | `2c3c8b4810995b31ce472eea063d3480478cf5ff2b4fae840664b45d4c6dee7f` |

## 1.5.2

`pynari-vulkan` for linux and windows, and `pynari` for macOS; for `pynari`
on linux and windows, 1.5.1 remains the latest version.

Fixes a bug in barney-vkn (`0f6214d`): if the heap of the python process
was right above the addresses that the GPU's memory starts at, creating
the renderer either failed with "out of device memory", or used up all of
the machine's memory. This depends on where linux puts the heap, so it
happened in some runs only, and only with pythons that are non-PIE
executables. It was never seen on windows, but the 1.5.1 windows wheels
have the same code.

Sources, for all `pynari-vulkan` wheels:

| Project    | Branch         | Commit                                     |
|------------|----------------|--------------------------------------------|
| pynari     | `main`         | `b7741a8b042851eaa46ac3b0a40c9e98e2274856` |
| barney-vkn | `main`         | `0f6214d390105c7d4b9911bdfa8f06267035ae84` |
| ANARI-SDK  | `next_release` | `e0e371d1198dc5e00b704a6556cf9ade34c72bf6` |

### Windows (`win_amd64`)

Same tools as for 1.5.1. Every wheel was tested with `samples/sample01.py`
and `samples/sample04.py` on an RTX 4050.

| Wheel | SHA-256 |
|---|---|
| `pynari_vulkan-1.5.2-cp39-cp39-win_amd64.whl` | `ab0e7b249142b5c233dbce0ee5b1811446b9c0560838e9cfdd179039afc78316` |
| `pynari_vulkan-1.5.2-cp310-cp310-win_amd64.whl` | `a87ca64e1588b8ff98aa52dd69fb35255480fddc8e827adf72417d0706357ec7` |
| `pynari_vulkan-1.5.2-cp311-cp311-win_amd64.whl` | `b7edcb20055e248f4299f164c41b88ca208c4710c13e94a6b9b1f5da84f392d2` |
| `pynari_vulkan-1.5.2-cp312-cp312-win_amd64.whl` | `14d5cdf296986d2ddb696ea37e56bd1d875f025c4214b0609587cc845aed8c88` |
| `pynari_vulkan-1.5.2-cp313-cp313-win_amd64.whl` | `f8560ee4fbc71146e65b66ad0980e56af1e665eba80ea06e9f203cbe3e364da4` |
| `pynari_vulkan-1.5.2-cp314-cp314-win_amd64.whl` | `d97b02c484bd36422a6846445a8793d18b3ed6144149ca4b3c9181a8b98df6b4` |

### Linux (`manylinux_2_28_x86_64`)

- built in docker, with `docker/wheels/Dockerfile.vulkan`
- repaired with auditwheel 6.8.2

Every wheel was tested with `samples/sample01.py` and
`samples/sample04.py` on a Quadro RTX 8000 (driver 610.57.04), and the
python 3.12 and 3.13 ones also with the heap at the addresses that
triggered the bug.

| Wheel | SHA-256 |
|---|---|
| `pynari_vulkan-1.5.2-cp39-cp39-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `2f3cad4b7246365097a90602e29e59c2d334e63b27e77dabebcba223e4bf3acf` |
| `pynari_vulkan-1.5.2-cp310-cp310-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `fc45b5c4a0fca0eb31b6c349862f012a2c666839374f425ff39d9b1efbe25370` |
| `pynari_vulkan-1.5.2-cp311-cp311-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `ad97ba8266ab52fb414af6632418ca8e4306de617f72580e9d80e2a44af6428a` |
| `pynari_vulkan-1.5.2-cp312-cp312-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `2041908b4980bf43054b106ff39f42f0cd4ddf6ec03726c8c1be3842e9e8d89f` |
| `pynari_vulkan-1.5.2-cp313-cp313-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `2cddcd23fc706d933b1e0a246eaa11cd2a9911f138d530ddeb0661ae93fb048a` |
| `pynari_vulkan-1.5.2-cp314-cp314-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `f0d3e6fa507da0d99cc6b02736c529d913e674274b7d7549cf2e81d2497a5f0b` |

### macOS (`macosx_15_0_arm64`), `pynari`

The first macOS wheels with a GPU renderer: these embed barney-metal, with
backends `metal;cpu`.

| Project      | Branch         | Commit                                     |
|--------------|----------------|--------------------------------------------|
| pynari       | `pynari-metal` | `23ef51a43eaa9e2b319253c1f893b5a749fe8f0a` |
| barney-metal | `iw/metal` of https://github.com/ingowald/barney | `6ba0254351a176f7737fcfb847527c87a2b68277` |
| ANARI-SDK    | `next_release` | `e0e371d1198dc5e00b704a6556cf9ade34c72bf6` |

- Xcode 27.2 (Apple clang 21.0.0), slang 2026.24

Every wheel was tested with `samples/sample04.py` on an Apple M5 with macOS
26.6, with both metal and (GPU hidden) cpu backend. *Not* tested: any other
Mac, and macOS 15.

| Wheel | SHA-256 |
|---|---|
| `pynari-1.5.2-cp39-cp39-macosx_15_0_arm64.whl` | `8f084fc540e62f01d402e59f86e308e730f92f0e40bf361cc2a5002d48278ef4` |
| `pynari-1.5.2-cp310-cp310-macosx_15_0_arm64.whl` | `0fffdc86bf9e265e70066fd8cc4caaea17fe3b8fd1668be294a42aa4b32c4b26` |
| `pynari-1.5.2-cp311-cp311-macosx_15_0_arm64.whl` | `258db9c4e3159761bffdf8d1fb7267f8a9a668e0d9dae8130890ef00eb0f302d` |
| `pynari-1.5.2-cp312-cp312-macosx_15_0_arm64.whl` | `74fe783d0be44585203bef3c13be917f36e03d2cb59a2d1c8e6cd04761629fe9` |
| `pynari-1.5.2-cp313-cp313-macosx_15_0_arm64.whl` | `019ee1c2fdb3486032aa7c4f7a60f420ea2e38b57286c75358eda67afdd34fb6` |
| `pynari-1.5.2-cp314-cp314-macosx_15_0_arm64.whl` | `fc311a5dec348cbae76283767beec2196ff5a61608211a4bfa5d7be8a87b290e` |

## 1.5.1

Sources, for all wheels:

| Project    | Branch              | Commit                                     |
|------------|---------------------|--------------------------------------------|
| pynari     | `main`              | `49bec03f2c560a5398531196df469ebf9d2ee03e` |
| barney     | `iw/kill-multi-rtc` | `f050ad2cb8fa2cb78ca75694d57fcfb116bfc588` |
| barney-vkn | `main`              | `987e7a6af5be68dceb1ba55fc26ef5cb6acdb00b` |
| ANARI-SDK  | `next_release`      | `e0e371d1198dc5e00b704a6556cf9ade34c72bf6` |

`pynari` embeds barney, with backends `optix;cpu` and AVX2 kernels;
`pynari-vulkan` embeds barney-vkn, with backend `vulkan`.

### Windows (`win_amd64`)

- `pynari`: CUDA 12.8 (nvcc 12.8.61), `CMAKE_CUDA_ARCHITECTURES=all-major`
- `pynari-vulkan`: Vulkan SDK 1.4.341.1, slang 2026.1.1
- Visual Studio 2022 (MSVC 19.44.35230); `anari.dll`: Visual Studio 2026
  (MSVC toolset 14.52.37025)
- repaired with delvewheel 1.13.4

Every wheel was tested with `samples/sample04.py` on an RTX 4050:
`pynari` with both optix and (GPU hidden) cpu backend, `pynari-vulkan`
with the vulkan backend.

| Wheel | SHA-256 |
|---|---|
| `pynari-1.5.1-cp39-cp39-win_amd64.whl` | `a6a1e9b1ab591b4d592a2980d8f880cfef41bffce272a29266a0b6b59f6a6efb` |
| `pynari-1.5.1-cp310-cp310-win_amd64.whl` | `67d9ced6cc3643ec4c969744bfe8670367434b5965a8f153b3dc2e8cd7403b61` |
| `pynari-1.5.1-cp311-cp311-win_amd64.whl` | `4b26c2095bf2bfb264913b45e52d9bcf7cb52c96581c8c452888810a77aebbe1` |
| `pynari-1.5.1-cp312-cp312-win_amd64.whl` | `335b84e92e87aaf13f994f28557e71fc11054b4ca24f59b1a5ef921d22f5430d` |
| `pynari-1.5.1-cp313-cp313-win_amd64.whl` | `5a3f197175f6275eb30f6175c92d89b5579d96d582be36409d60d39d7ea5d2cb` |
| `pynari-1.5.1-cp314-cp314-win_amd64.whl` | `1e6fb0382f74c2abed4f320b8ae23e27cda3c44179216988639ce5cc534fa8d0` |

| Wheel | SHA-256 |
|---|---|
| `pynari_vulkan-1.5.1-cp39-cp39-win_amd64.whl` | `81e58a25d8c027273dca9b233d28e2b21d10a2ec290aaa575ba52ecdd14a8864` |
| `pynari_vulkan-1.5.1-cp310-cp310-win_amd64.whl` | `0aa7a2e13c467824423d867ad493ba944d242382060aa7fd7cc8b6586d16ad73` |
| `pynari_vulkan-1.5.1-cp311-cp311-win_amd64.whl` | `7c4518c8f737c2f7ca61078da007823dc25ea74dc338a3ec8cfe02a7c9d48b31` |
| `pynari_vulkan-1.5.1-cp312-cp312-win_amd64.whl` | `d00f5f290e029920645de4579340cbbd559fc379752a82ed32ebf7087f82ea2a` |
| `pynari_vulkan-1.5.1-cp313-cp313-win_amd64.whl` | `0a51e9ea59967140207949d728ef5247182dd9a3798b0c965c1259b439389206` |
| `pynari_vulkan-1.5.1-cp314-cp314-win_amd64.whl` | `ce1855e8a0edac7c043ef4f833344ee8232da9265978801d253b70511efdd028` |

### Linux (`manylinux_2_28_x86_64`), `pynari` only

- built in docker, with `docker/wheels/Dockerfile`: CUDA 12.8 (nvcc
  12.8.93), `CMAKE_CUDA_ARCHITECTURES=all-major`, gcc 14.2.1
- repaired with auditwheel 6.8.2

Every wheel was tested with the cpu backend, in `python:3.X-slim`, and
the python 3.12 one also in WSL, where OptiX does not work, and it has to
fall back to the cpu backend. After the upload, every wheel was also
tested with the optix backend, on a Quadro RTX 8000 (driver 610.57.04).

| Wheel | SHA-256 |
|---|---|
| `pynari-1.5.1-cp39-cp39-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `ac02866bc0625044a93db825f8c5aaba44a20f0c83ff6aff8b396aaa62dbeacd` |
| `pynari-1.5.1-cp310-cp310-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `0009efd10df3ca6684e3e5d22ec8c7cdb68bf7e3359c7c2025a992c6d9210041` |
| `pynari-1.5.1-cp311-cp311-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `b5c2b6b8ad4317adc9f0bb7a6a246ee0802d8174dab169718e54726d140a1898` |
| `pynari-1.5.1-cp312-cp312-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `a87ffd2d069ffe0b832b79ef113101ada205af48971eb7e35e932561a2b65428` |
| `pynari-1.5.1-cp313-cp313-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `348404070ed259fca0b1503f335587edee4e23af557cab7233412dff4ffa7204` |
| `pynari-1.5.1-cp314-cp314-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `d5b63ac822fc777f17a715c0e48ebf404f2713f442ba3f46949ee512d7ce291f` |

## 1.4.2

### Windows (`win_amd64`)

Sources:

| Project   | Branch               | Commit                                     |
|-----------|----------------------|--------------------------------------------|
| pynari    | `iw/wheels`          | `52f769e51e41114f038c21dfdc1068bde49a3928` |
| barney    | `iw/kill-multi-rtc`  | `8059b67ec97ef753e603fafba1d7943f9e2b17c0` |
| ANARI-SDK | `next_release`       | `e0e371d1198dc5e00b704a6556cf9ade34c72bf6` |

(This ANARI-SDK commit is 8 commits after `v0.17.1`, and identifies
itself as 0.18.0. barney's submodules are at the commits that barney
commit refers to.)

Build configuration:

- barney is statically embedded, with backends `optix;cpu`
- CUDA 12.8 (nvcc 12.8.61), `CMAKE_CUDA_ARCHITECTURES=all-major`
- pynari and barney: Visual Studio 2022 (MSVC 19.44.35230); CUDA 12.8
  does not support Visual Studio 2026 as host compiler
- `anari.dll`: Visual Studio 2026 (MSVC toolset 14.52.37025)
- CMake 3.31.5, with Ninja
- repaired with delvewheel 1.13.4, which bundles `msvcp140.dll` and
  `msvcp140_atomic_wait.dll` (from the 14.52.37025 redistributable)

On the CUDA version: barney's OptiX programs are embedded as PTX, which
a driver can only load if it is at least as new as the CUDA version that
generated it. Wheels built with CUDA 13.5, for example, fail with
`CUDA_ERROR_UNSUPPORTED_PTX_VERSION` on a driver that supports CUDA 13.3.

Files (SHA-256):

| Wheel                                    | SHA-256                                                            |
|------------------------------------------|--------------------------------------------------------------------|
| `pynari-1.4.2-cp39-cp39-win_amd64.whl`   | `49f21863f8ccf983979536c0e1951d0787e5d04d6a2c1ab1d4ca4e0e99eda2cb` |
| `pynari-1.4.2-cp310-cp310-win_amd64.whl` | `569a7e27991a96e3758fa2503113f7e1980ceb2d9e7c12e40c9685f5083ffa79` |
| `pynari-1.4.2-cp311-cp311-win_amd64.whl` | `360d54f8036a21e40108196da4ab2a83f89fa2458b9345c36a9260eb4d96e51b` |
| `pynari-1.4.2-cp312-cp312-win_amd64.whl` | `ecf63bcbdae8376cc8f4385f5beb271f7b1c34e9ec26278c8c5ca65285612ae6` |
| `pynari-1.4.2-cp313-cp313-win_amd64.whl` | `feae9b82d9db30e0f043b88caf930f9a91355adc77c60d43d5cb7964760bdb13` |
| `pynari-1.4.2-cp314-cp314-win_amd64.whl` | `023dff4302071983180bc8a4f849e348bd4bc5da771d8b0e409c26ed960e605f` |
