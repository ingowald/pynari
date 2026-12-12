#!/bin/bash
# builds manylinux pynari wheels (with embedded barney) in docker.
#
#   docker/wheels/build-linux-wheels.sh <barney-source-dir> [output-dir]
#
# output-dir defaults to ./wheelhouse. Optional env vars:
#   PYTHONS    - python tags to build for (default: cp39 .. cp314)
#   BACKENDS   - barney backends to embed (default: "optix;cpu")
#   CUDA_ARCHS - CUDA architectures (default: all-major)
#   JOBS       - parallel compile jobs (default: all cores)
set -euo pipefail

if [ $# -lt 1 ]; then
  echo "usage: $0 <barney-source-dir> [output-dir]" >&2
  exit 1
fi
here=$(cd "$(dirname "$0")" && pwd)
pynari=$(cd "${here}/../.." && pwd)
barney=$(cd "$1" && pwd)
out=$(mkdir -p "${2:-${pynari}/wheelhouse}" && cd "${2:-${pynari}/wheelhouse}" && pwd)
# build dirs and compiler cache, kept across runs
work=${WORK_DIR:-${pynari}/build-wheels}
mkdir -p "${work}"

image=pynari-wheel-builder
docker build --build-arg JOBS="${JOBS:-}" -t ${image} "${here}"

docker run --rm \
  --user "$(id -u):$(id -g)" \
  -e HOME=/work \
  -e PYTHONS -e BACKENDS -e CUDA_ARCHS \
  ${JOBS:+-e CMAKE_BUILD_PARALLEL_LEVEL="${JOBS}"} \
  -v "${pynari}:/src/pynari:ro" \
  -v "${barney}:/src/barney:ro" \
  -v "${work}:/work" \
  -v "${out}:/out" \
  ${image} \
  bash /src/pynari/docker/wheels/build-inside-container.sh
