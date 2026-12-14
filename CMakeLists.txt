# ======================================================================== #
# Copyright 2024-2026 Ingo Wald                                            #
#                                                                          #
# Licensed under the Apache License, Version 2.0 (the "License");          #
# you may not use this file except in compliance with the License.         #
# You may obtain a copy of the License at                                  #
#                                                                          #
#     http://www.apache.org/licenses/LICENSE-2.0                           #
#                                                                          #
# Unless required by applicable law or agreed to in writing, software      #
# distributed under the License is distributed on an "AS IS" BASIS,        #
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. #
# See the License for the specific language governing permissions and      #
# limitations under the License.                                           #
# ======================================================================== #

set(PYNARI_VERSION_MAJOR 1)
set(PYNARI_VERSION_MINOR 6)
set(PYNARI_VERSION_PATCH 0)

cmake_minimum_required(VERSION 3.28)

if(${CMAKE_VERSION} VERSION_GREATER_EQUAL 3.18)
  cmake_policy(SET CMP0104 NEW)
endif()

set(CMAKE_BUILD_TYPE_INIT "Release")
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# project command is required to come after cmake_minimum_required command.
set(PYNARI_VERSION ${PYNARI_VERSION_MAJOR}.${PYNARI_VERSION_MINOR}.${PYNARI_VERSION_PATCH})
project(pynari VERSION ${PYNARI_VERSION} LANGUAGES C CXX)
if (CMAKE_BUILD_TYPE)
  set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Release" "Debug" 
    "MinSizeRel" "RelWithDebInfo")
endif()

set(PYNARI_HAVE_CUDA OFF)
include(CheckLanguage)
set(CUDA_ARCHITECTURES_INIT "all-major")
# (the pynari-vulkan wheels turn this off, so that they don't depend on
# whether the build machine happens to have CUDA installed)
option(PYNARI_ENABLE_CUDA "use CUDA, if there is a CUDA compiler" ON)
if (PYNARI_ENABLE_CUDA)
  check_language(CUDA)
endif()
if (PYNARI_ENABLE_CUDA AND CMAKE_CUDA_COMPILER)
  enable_language(CUDA)
  set(PYNARI_HAVE_CUDA ON)
  message("found CUDA: ${CMAKE_CUDA_COMPILER}")
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR})
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR})
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR})

find_package(anari 0.17.0 COMPONENTS code_gen)

option(PYNARI_USE_INSTALLED_PYBIND "Use Installed pybind11 instead of building it" OFF)
if (PYNARI_USE_INSTALLED_PYBIND)
  find_package(pybind11 CONFIG REQUIRED)
else()
  set(PYBIND11_FINDPYTHON ON)
  add_subdirectory(external/pybind11 build_pybin EXCLUDE_FROM_ALL)
endif()
if (NOT (TARGET stb_image))
  add_subdirectory(external/stb_image  EXCLUDE_FROM_ALL)
endif()

# ------------------------------------------------------------------
# optionally embed barney: statically link barney's ANARI device into
# the pynari module, and use it for newDevice('default') whenever no
# ANARI_LIBRARY is set - so a wheel built this way renders without
# needing any separately installed (or dynamically loaded) device.
# ------------------------------------------------------------------
option(PYNARI_EMBED_BARNEY
  "statically link barney's ANARI device into pynari, and use it as 'default' device"
  OFF)
if (APPLE)
  # requires barney-metal
  set(PYNARI_EMBED_BARNEY_BACKENDS_DEFAULT "metal;cpu")
else()
  set(PYNARI_EMBED_BARNEY_BACKENDS_DEFAULT "optix;cpu")
endif()
set(PYNARI_EMBED_BARNEY_BACKENDS "${PYNARI_EMBED_BARNEY_BACKENDS_DEFAULT}" CACHE STRING
  "barney backends to embed, in the order in which they get tried at runtime ('vulkan' requires barney-vkn, 'metal' requires barney-metal)")
set(PYNARI_BARNEY_SOURCE_DIR "" CACHE PATH
  "barney (or barney-vkn, or barney-metal) source tree; with PYNARI_EMBED_BARNEY, barney gets built from this as part of pynari")
if (PYNARI_EMBED_BARNEY)
  if (NOT PYNARI_BARNEY_SOURCE_DIR)
    message(FATAL_ERROR "PYNARI_EMBED_BARNEY requires PYNARI_BARNEY_SOURCE_DIR "
      "(the barney source tree to build barney from)")
  endif()
  foreach (backend cpu cuda optix hip hiprt vulkan metal)
    string(TOUPPER ${backend} BACKEND)
    if (${backend} IN_LIST PYNARI_EMBED_BARNEY_BACKENDS)
      set(BARNEY_BACKEND_${BACKEND} ON CACHE BOOL "" FORCE)
    else()
      set(BARNEY_BACKEND_${BACKEND} OFF CACHE BOOL "" FORCE)
    endif()
  endforeach()
  # barney's own embree build is SSE4.2-only; for the embedded cpu
  # backend also build embree's AVX2 kernels. embree selects the best
  # ISA at runtime, so SSE4.2 remains the baseline requirement. AVX has
  # to be enabled along with AVX2: embree compiles some code shared by
  # all 8-wide ISAs only as part of its AVX build, and fails to link
  # without it. (FORCE, so this also applies to build dirs configured
  # before.)
  option(PYNARI_EMBREE_AVX2
    "build embree's AVX2 kernels for the embedded barney cpu backend" ON)
  if (CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
    set(EMBREE_ISA_AVX  ${PYNARI_EMBREE_AVX2} CACHE BOOL "" FORCE)
    set(EMBREE_ISA_AVX2 ${PYNARI_EMBREE_AVX2} CACHE BOOL "" FORCE)
  endif()
  # none of this uses C++20 modules, but newer cmakes would still scan all
  # of barney-vkn's sources for them, which also does not work with ccache
  set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
  # EXCLUDE_FROM_ALL: only build the parts of barney pynari links to
  add_subdirectory(${PYNARI_BARNEY_SOURCE_DIR} embedded_barney EXCLUDE_FROM_ALL)
endif()

add_subdirectory(pynari)

# ------------------------------------------------------------------
# code formatting (see .clang-format):
#   'format'       - reformats all pynari sources in place
#   'format-check' - fails if any source is not properly formatted
# ------------------------------------------------------------------
find_program(CLANG_FORMAT_EXECUTABLE NAMES clang-format)
if (CLANG_FORMAT_EXECUTABLE)
  file(GLOB PYNARI_FORMAT_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/pynari/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/pynari/*.h
    ${CMAKE_CURRENT_SOURCE_DIR}/pynari/*.cu
    )
  add_custom_target(format
    COMMAND ${CLANG_FORMAT_EXECUTABLE} -i ${PYNARI_FORMAT_SOURCES}
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "formatting pynari sources with clang-format"
    VERBATIM)
  add_custom_target(format-check
    COMMAND ${CLANG_FORMAT_EXECUTABLE} --dry-run --Werror ${PYNARI_FORMAT_SOURCES}
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "checking formatting of pynari sources"
    VERBATIM)
endif()
