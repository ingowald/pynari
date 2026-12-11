# What the PyPI wheels were built from

For each `pynari` release on PyPI, this file records the exact sources
and tools its wheels were built with. When uploading new wheels, please
add them here.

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
