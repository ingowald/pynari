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

Status: released on PyPI, see the "1.5.1" entry below - except for the
linux `pynari-vulkan` wheels. Those are built (from the same commits),
but not uploaded: they still have to be tested on a linux machine with a
GPU that supports hardware ray tracing. On mesa's software vulkan driver
(lavapipe; made to look like a GPU) they create a device and compile all
pipelines, but then fail, either in the "sampler mem not aligned" check
or with a segfault. Whether that is the driver or the wheel is not known.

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
- On linux, `JOBS=5` (or similar) limits the number of parallel compile
  jobs. With one per core, embree needed more than the 7 GB of memory that
  WSL had, and the compiler got killed.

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

## `pynari-metal`

Status: trial wheels built and tested, but nothing released yet. Those were
built from commits that had not been pushed; build the ones to release from
pushed commits, then add them here in the same form as the others.

Building, on a Mac with Apple Silicon:

    scripts/build-macos-wheels.sh <barney-metal-dir>

This builds python 3.9-3.14 by default (set `PYTHONS="3.13"` for fewer), in
`build-wheels-metal/`, and writes the wheels to `wheelhouse/`. It requires
Xcode with its Metal toolchain (`xcodebuild -downloadComponent
MetalToolchain`), `slangc`, cmake, ninja, and uv; it builds the ANARI SDK
by itself. The wheels are for macOS 15 and newer, as barney's Metal backend
uses features that older ones do not have. They need no repairing, since
libanari is already in there and everything else comes with macOS.

Testing: the same as for `pynari-vulkan`, but has to print `created embedded
barney device (backend 'metal')`.

Trial wheels of 2026-12-13 (version 1.5.1):

- barney-metal, branch `metal/main`, `6ba0254351a176f7737fcfb847527c87a2b68277`
  (based on barney `f050ad2` and barney-vkn `987e7a6`); ANARI-SDK
  `e0e371d1198dc5e00b704a6556cf9ade34c72bf6`
- Xcode 27.2 (Apple clang 21.0.0), slang 2026.24
- every wheel was tested in a clean environment, with `samples/sample04.py`,
  on an Apple M5 with macOS 26.6. *Not* tested: any other Mac, and macOS 15.

| Wheel | SHA-256 |
|---|---|
| `pynari_metal-1.5.1-cp39-cp39-macosx_15_0_arm64.whl` | `1b7e31222347b9da928f05c574c9df7790969709e0ce89db30e0446e5ee7523c` |
| `pynari_metal-1.5.1-cp310-cp310-macosx_15_0_arm64.whl` | `e974fcb64a674387f3fd86520e73266e606aa6616dfc347b6331588fc117cdea` |
| `pynari_metal-1.5.1-cp311-cp311-macosx_15_0_arm64.whl` | `a9ae8bb41f3744c8de67292b322c5a840197a08c660e54dfea3b0fe4ade1c587` |
| `pynari_metal-1.5.1-cp312-cp312-macosx_15_0_arm64.whl` | `80bdb1fcd45a699135b437ed140deb3fe8f7242a9d9f1a4df4d4f53a8f308788` |
| `pynari_metal-1.5.1-cp313-cp313-macosx_15_0_arm64.whl` | `10f70b6d0f7f841d0f3091fe6f0bed908e0b608d2dd36d2aa91d369c4eb51749` |
| `pynari_metal-1.5.1-cp314-cp314-macosx_15_0_arm64.whl` | `860e9fc93c855b60e684b30a0a436d643f96c62896c1442d770da2271e69e0ec` |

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
fall back to the cpu backend. *Not* tested: the optix backend, as there
was no linux machine with working OptiX.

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
