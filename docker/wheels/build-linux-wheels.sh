#!/bin/bash
# builds manylinux wheels in docker: either 'pynari' (with embedded
# barney), or 'pynari-vulkan' (with embedded barney-vkn).
#
#   docker/wheels/build-linux-wheels.sh [--vulkan] <barney-source-dir> [output-dir]
#
# With --vulkan, this builds 'pynari-vulkan', and <barney-source-dir> has
# to be a checkout of barney-vkn. output-dir defaults to ./wheelhouse.
# Optional env vars:
#   PYTHONS    - python tags to build for (default: cp39 .. cp314)
#   BACKENDS   - barney backends to embed (default: "optix;cpu"; not for --vulkan)
#   CUDA_ARCHS - CUDA architectures (default: all-major; not for --vulkan)
#   JOBS       - parallel compile jobs (default: all cores)
#   WORK_DIR   - build directories and compiler cache (default:
#                ./build-wheels, or ./build-wheels-vulkan)
set -euo pipefail

package=pynari
if [ "${1:-}" = "--vulkan" ]; then
  package=pynari-vulkan
  shift
fi
if [ $# -lt 1 ]; then
  echo "usage: $0 [--vulkan] <barney-source-dir> [output-dir]" >&2
  exit 1
fi
here=$(cd "$(dirname "$0")" && pwd)
pynari=$(cd "${here}/../.." && pwd)
barney=$(cd "$1" && pwd)
out=$(mkdir -p "${2:-${pynari}/wheelhouse}" && cd "${2:-${pynari}/wheelhouse}" && pwd)

# fail early if this is the wrong barney, or submodules are missing
if [ ${package} = pynari-vulkan ]; then
  image=pynari-vulkan-wheel-builder
  dockerfile=Dockerfile.vulkan
  default_work=${pynari}/build-wheels-vulkan
  needs=submodules/vulkanite/CMakeLists.txt
else
  image=pynari-wheel-builder
  dockerfile=Dockerfile
  default_work=${pynari}/build-wheels
  needs=submodules/embree/CMakeLists.txt
fi
if [ ! -e "${barney}/${needs}" ]; then
  echo "${barney} has no ${needs}: either this is the wrong barney for" \
       "building ${package}, or its submodules are missing" \
       "(git submodule update --init --recursive)" >&2
  exit 1
fi

# build dirs and compiler cache, kept across runs
work=${WORK_DIR:-${default_work}}
mkdir -p "${work}"

docker build --build-arg JOBS="${JOBS:-}" -t ${image} \
  -f "${here}/${dockerfile}" "${here}"

docker run --rm \
  --user "$(id -u):$(id -g)" \
  -e HOME=/work \
  -e PACKAGE=${package} \
  -e PYTHONS -e BACKENDS -e CUDA_ARCHS \
  ${JOBS:+-e CMAKE_BUILD_PARALLEL_LEVEL="${JOBS}"} \
  -v "${pynari}:/src/pynari:ro" \
  -v "${barney}:/src/barney:ro" \
  -v "${work}:/work" \
  -v "${out}:/out" \
  ${image} \
  bash /src/pynari/docker/wheels/build-inside-container.sh
