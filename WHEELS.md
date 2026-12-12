# What the PyPI wheels were built from

For each `pynari` and `pynari-vulkan` release on PyPI, this file records
the exact sources and tools its wheels were built with. When uploading
new wheels, please add them here.

By default, the 1.5.1 wheels embed these versions of barney:

| Package         | Embedded renderer | Sources | Backends |
|-----------------|-------------------|---------|----------|
| `pynari`        | barney 1.5.0      | https://github.com/ingowald/barney, branch `iw/kill-multi-rtc` | `optix;cpu` |
| `pynari-vulkan` | barney-vkn 1.5.0  | https://github.com/vulkanite/barney-vkn, branch `main` | `vulkan` |

## Building 1.5.1: what to do

(Once the 1.5.1 wheels are released, replace this section with a regular
"1.5.1" entry, in the same form as the one for 1.4.2 below.)

New since 1.4.2: the embedded embree (cpu backend) is built with AVX and
AVX2 kernels in addition to SSE4.2; embree picks the best one at runtime.
Also new is the `pynari-vulkan` package, which embeds barney-vkn. And
`pynari` now falls back to the cpu backend, with a warning, if there is a
GPU but OptiX cannot be used (eg, in WSL, or with too old a driver).
(1.4.3 and 1.5.0 were tagged, but never released; 1.5.1 takes their
place. `v1.5.0` does not have `pynari-vulkan`, so don't build from it.)

Status: windows and linux wheels both get built on the windows machine,
the linux ones in docker. 1.5.1 linux wheels have so far neither been
built nor uploaded. A trial build of the same AVX2 change (linux, CUDA
13.3, still labelled 1.4.2) worked, but must not be uploaded. On windows,
trial builds of both packages (python 3.12) worked, including the AVX2
kernels. On linux, `pynari-vulkan` was only built outside of docker.

Before building:

- **Finish 1.4.2 first.** Anything still to be built or uploaded as
  1.4.2 has to be built from pynari `52f769e`, not from the head of
  `main`, which is 1.5.1. PyPI does not allow replacing a file once
  it is uploaded.
- **Sources:** pynari `main`; for `pynari`, barney `iw/kill-multi-rtc`
  (`f050ad2` or later); for `pynari-vulkan`, barney-vkn `main` (`987e7a6`
  or later). Older ones do not have `bnUnusableReason()`, and fail to link. Clone both barneys with `--recurse-submodules`. All should
  be clean checkouts of pushed commits: the build scripts use whatever
  is on disk, including uncommitted changes.
- **CUDA 12.8 for linux, too** (see the note on CUDA versions under
  1.4.2). `docker/wheels/Dockerfile` already says
  `CUDA_VERSION=12-8`.
- **Tag:** there is no `v1.5.1` tag yet, so that problems found while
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
  script prints which one it uses. CUDA is not needed.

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
- Start with empty work directories (`build-wheels/`) and output
  directory (`wheelhouse/`). Both are kept across runs, and build
  directories configured with another CUDA version should not be reused.
  Save any 1.4.2 wheels that still have to be uploaded first.
- `PYNARI_EMBREE_AVX2` (default ON) controls the AVX2 kernels. It turns
  on `EMBREE_ISA_AVX` as well, and has to: with only `EMBREE_ISA_AVX2`,
  the linux module builds, but fails to import with undefined
  `embree::CurveNi<8>` symbols. Should the AVX2 kernels not build with
  MSVC, `$env:CMAKE_ARGS = "-DPYNARI_EMBREE_AVX2=OFF"` before running the
  windows script turns them off; use an empty work directory then, and
  note it here.
- The linux trial wheels were about 19.5 MB each (12.4 MB without AVX2).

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
- Every `pynari-vulkan` wheel: the same, but on a machine with a GPU that
  supports hardware ray tracing, as there is no cpu fallback. This has to
  print `created embedded barney device (backend 'vulkan')`. Also check
  that the wheel does not contain `vulkan-1.dll` (or `libvulkan.so`).
- Make sure `ANARI_LIBRARY` is not set in any of these tests; if it is, pynari
  loads that library instead of the embedded barney.

After uploading: record commits, toolchain, and SHA-256 sums here.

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
