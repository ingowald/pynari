#!/bin/bash
# runs inside the wheel-build container (see build-linux-wheels.sh):
# builds one pynari wheel (with embedded barney) per python version,
# and repairs it into a manylinux wheel.
set -euo pipefail

PYTHONS=${PYTHONS:-"cp39-cp39 cp310-cp310 cp311-cp311 cp312-cp312 cp313-cp313 cp314-cp314"}
BACKENDS=${BACKENDS:-"optix;cpu"}
CUDA_ARCHS=${CUDA_ARCHS:-"all-major"}

# ccache makes the per-python rebuilds of (python-independent) barney
# cheap; the cache lives in the mounted work dir, so it also survives
# across runs
export CCACHE_DIR=/work/ccache
export CCACHE_MAXSIZE=20G

# barney's embree submodule writes generated files into its source
# tree, so build from a writable copy of the (read-only mounted)
# barney sources, without its build directories. the copy always
# lands at the same path, so ccache hits survive across runs
echo "=== copying barney sources ==="
rm -rf /work/barney-src
mkdir -p /work/barney-src
tar -C /src/barney \
  --exclude=./bin --exclude='./build*' --exclude=./awt-bin --exclude=./.git \
  -cf - . | tar -C /work/barney-src -xf -

mkdir -p /work/raw /out
for py in ${PYTHONS}; do
  echo "=== building wheel for ${py} ==="
  /opt/python/${py}/bin/python -m pip wheel /src/pynari \
    --no-deps -w /work/raw \
    -Cbuild-dir=/work/build/{wheel_tag} \
    -Ccmake.define.PYNARI_EMBED_BARNEY=ON \
    -Ccmake.define.PYNARI_BARNEY_SOURCE_DIR=/work/barney-src \
    "-Ccmake.define.PYNARI_EMBED_BARNEY_BACKENDS=${BACKENDS}" \
    "-Ccmake.define.CMAKE_CUDA_ARCHITECTURES=${CUDA_ARCHS}" \
    -Ccmake.define.CMAKE_C_COMPILER_LAUNCHER=ccache \
    -Ccmake.define.CMAKE_CXX_COMPILER_LAUNCHER=ccache \
    -Ccmake.define.CMAKE_CUDA_COMPILER_LAUNCHER=ccache
done

echo "=== repairing wheels ==="
for whl in /work/raw/pynari-*.whl; do
  # libcuda comes with the user's nvidia driver, never with a wheel
  auditwheel repair --exclude libcuda.so.1 -w /out "${whl}"
done
ls -la /out
