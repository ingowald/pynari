#!/bin/bash
# builds the 'pynari-metal' wheels (macOS on apple silicon), one for each
# python version.
#
#   build-macos-wheels.sh <barney-metal-dir> [<work-dir> [<output-dir>]]
#
# Requires Xcode with its metal toolchain, slangc, cmake, ninja, git, and
# uv (https://docs.astral.sh/uv), which also provides the python versions.
# By default this uses build-wheels-metal/ and wheelhouse/, like the
# scripts for the other platforms do.
#
# Environment variables:
#   PYTHONS        python versions to build for, default "3.9 3.10 ... 3.14"
#   ANARI_VERSION  commit of the ANARI SDK
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
if [ $# -lt 1 ] || [ $# -gt 3 ]; then sed -n '2,17p' "$0"; exit 1; fi
BARNEY="$(cd "$1" && pwd)"
WORK="${2:-${ROOT}/build-wheels-metal}"
OUT="${3:-${ROOT}/wheelhouse}"
PYTHONS="${PYTHONS:-3.9 3.10 3.11 3.12 3.13 3.14}"
ANARI_VERSION="${ANARI_VERSION:-e0e371d1198dc5e00b704a6556cf9ade34c72bf6}"

# oldest macOS that barney's metal backend supports; also ends up in the
# wheels' file names, so pip won't install them on anything older
export MACOSX_DEPLOYMENT_TARGET=15.0

# don't put any paths of this machine into the binaries (__FILE__ etc)
export CFLAGS="-ffile-prefix-map=${BARNEY}=barney -ffile-prefix-map=${ROOT}=pynari"
export CXXFLAGS="${CFLAGS}"
export OBJCXXFLAGS="${CFLAGS}"

for tool in slangc cmake ninja git uv; do
  command -v ${tool} > /dev/null || { echo "'${tool}' not found" >&2; exit 1; }
done
if [ ! -f "${BARNEY}/barney/rtcore/metal.cmake" ]; then
  echo "${BARNEY} is not a version of barney that has a metal backend" >&2
  exit 1
fi

mkdir -p "${WORK}" "${OUT}"
WORK="$(cd "${WORK}" && pwd)"; OUT="$(cd "${OUT}" && pwd)"

# the SDK gets built here, too, because it has to be for the same
# deployment target, and is what the wheels contain
ANARI="${WORK}/anari-${ANARI_VERSION}"
if [ ! -d "${ANARI}/install/lib/cmake" ]; then
  echo "=== building ANARI SDK ${ANARI_VERSION} ==="
  git init -q "${ANARI}/src"
  git -C "${ANARI}/src" fetch -q --depth 1 \
    https://github.com/KhronosGroup/ANARI-SDK.git "${ANARI_VERSION}"
  git -C "${ANARI}/src" checkout -q FETCH_HEAD
  cmake -G Ninja -S "${ANARI}/src" -B "${ANARI}/build" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DCMAKE_INSTALL_PREFIX="${ANARI}/install" \
    -DBUILD_SHARED_LIBS=ON \
    -DBUILD_HELIDE_DEVICE=OFF \
    -DBUILD_REMOTE_DEVICE=OFF \
    -DBUILD_EXAMPLES=OFF \
    -DBUILD_TESTING=OFF \
    -DBUILD_VIEWER=OFF \
    -DBUILD_CTS=OFF \
    -DINSTALL_CODE_GEN_SCRIPTS=ON
  cmake --build "${ANARI}/build"
  cmake --install "${ANARI}/build"
fi

SOURCE="${WORK}/pynari-metal-src"
uv run --no-project --python 3.12 \
  "${ROOT}/scripts/make-variant-source.py" metal "${SOURCE}"

for py in ${PYTHONS}; do
  echo "=== building pynari-metal wheel for python ${py} ==="
  uv build --wheel --python "${py}" --managed-python -o "${OUT}" \
    -Cbuild-dir="${WORK}/build/{wheel_tag}" \
    -Ccmake.define.CMAKE_OSX_ARCHITECTURES=arm64 \
    -Ccmake.define.CMAKE_PREFIX_PATH="${ANARI}/install" \
    -Ccmake.define.PYNARI_ENABLE_CUDA=OFF \
    -Ccmake.define.PYNARI_EMBED_BARNEY=ON \
    -Ccmake.define.PYNARI_BARNEY_SOURCE_DIR="${BARNEY}" \
    -Ccmake.define.PYNARI_EMBED_BARNEY_BACKENDS=metal \
    "${SOURCE}"
done
# (nothing to repair: the only library these need that doesn't come with
# macOS is libanari, which is already in there)
ls -la "${OUT}"
