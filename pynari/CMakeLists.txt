# ======================================================================== #
# Copyright 2024-2025 Ingo Wald                                            #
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

set(CMAKE_INTERPROCEDURAL_OPTIMIZATION pybind11::thin_lto)

#find_package(anari)

set(CMAKE_CUDA_STANDARD 17)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQURIED ON)

pybind11_add_module(pynari
  # 'thin' objects that only handle the reference without any other
  # operations on it:
  Material.h
  Material.cpp
  Light.h
  Light.cpp
  World.h
  World.cpp
  Volume.h
  Volume.cpp
  Geometry.h
  Geometry.cpp
  Camera.h
  Camera.cpp
  Renderer.h
  Renderer.cpp
  Surface.h
  Surface.cpp
  SpatialField.h
  SpatialField.cpp
  Instance.h
  Instance.cpp

  # more complicted objects that require additional functions
  Group.h
  Group.cpp
  Context.h
  Context.cpp
  Object.h
  Object.cpp
  Library.h
  Library.cpp
  Device.h
  Device.cpp
  Array.h
  Array.cpp
  Frame.h
  Frame.cpp
  Sampler.h
  Sampler.cpp
  
  # the actual pybind11 bindings file
  bindings.cpp
#  dummy.cu
)
if (PYNARI_HAVE_CUDA)
  message("setting language to CUDA")
  set_source_files_properties(Library.cpp
    PROPERTIES 
    LANGUAGE CUDA
    )
endif()

set(CMAKE_BUILD_WITH_INSTALL_RPATH ON)
target_include_directories(pynari PUBLIC ${PROJECT_SOURCE_DIR})
set_target_properties(pynari PROPERTIES
  PYTHON_MODULE_NAME "pynari"
  )
target_link_libraries(pynari PUBLIC
  anari::anari
  )
if (CMAKE_CUDA_ARCHITECTURES)
  set_target_properties(pynari PROPERTIES
    CUDA_ARCHITECTURES ${CMAKE_CUDA_ARCHITECTURES}
    )
else()
  set_target_properties(pynari PROPERTIES
    CUDA_ARCHITECTURES all-major
    )
endif()

if (PYNARI_HAVE_CUDA)
  set_source_files_properties(Library.cpp
    PROPERTIES
    LANGUAGE CUDA
    )
  set_source_files_properties(Frame.cpp
    PROPERTIES
    LANGUAGE CUDA
    )
  target_compile_definitions(pynari PRIVATE -DPYNARI_HAVE_CUDA=1)
  set_target_properties(pynari PROPERTIES
    CUDA_SEPARABLE_COMPILATION ON
    POSITION_INDEPENDENT_CODE ON
    CUDA_RESOLVE_DEVICE_SYMBOLS ON
    CUDA_USE_STATIC_CUDA_RUNTIME ON
    BUILD_WITH_INSTALL_RPATH ON
    )
endif()

target_link_libraries(pynari
  PUBLIC
#  barney::anari_library_barney
  anari::helium
  anari::anari
  )

if (PYNARI_EMBED_BARNEY)
  # link the static per-backend barney devices, and generate a header
  # that tells Library.cpp which ones are available (in which order to
  # try them)
  set(PYNARI_EMBEDDED_BARNEY_BACKEND_LIST "")
  foreach (backend ${PYNARI_EMBED_BARNEY_BACKENDS})
    # (static library target built by barney, see PYNARI_BARNEY_SOURCE_DIR)
    if (NOT TARGET anari_library_barney_${backend}_static)
      message(FATAL_ERROR
        "PYNARI_EMBED_BARNEY: barney did not build backend '${backend}'"
        " (no target anari_library_barney_${backend}_static) - are that"
        " backend's dependencies (eg, CUDA for optix) available?")
    endif()
    target_link_libraries(pynari PRIVATE anari_library_barney_${backend}_static)
    string(APPEND PYNARI_EMBEDDED_BARNEY_BACKEND_LIST " F(${backend})")
  endforeach()
  configure_file(embeddedBarney.h.in
    ${CMAKE_CURRENT_BINARY_DIR}/pynari/embeddedBarney.h @ONLY)
  target_include_directories(pynari PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
  target_compile_definitions(pynari PRIVATE PYNARI_EMBED_BARNEY=1)
  message("pynari: embedding barney backends: ${PYNARI_EMBED_BARNEY_BACKENDS}")
endif()

# building for a pip wheel: install the module, its runtime
# dependencies, and the package's __init__.py into a 'pynari/'
# package directory. Defaults to ON when built through
# scikit-build-core (ie, 'pip install .' or 'pip wheel .'), which
# defines SKBUILD.
if (DEFINED SKBUILD)
  set(PYNARI_BUILD_FOR_PIP_DEFAULT ON)
else()
  set(PYNARI_BUILD_FOR_PIP_DEFAULT OFF)
endif()
option(PYNARI_BUILD_FOR_PIP "build/install for a python wheel"
  ${PYNARI_BUILD_FOR_PIP_DEFAULT})
message("PYNARI_BUILD_FOR_PIP ${PYNARI_BUILD_FOR_PIP}")
if (PYNARI_BUILD_FOR_PIP)
  if (NOT PYNARI_EMBED_BARNEY)
    find_package(barney REQUIRED)
  endif()
  message("building for pip...")
  if (APPLE)
    set_target_properties(pynari PROPERTIES INSTALL_RPATH "@loader_path")
  else()
    set_target_properties(pynari PROPERTIES INSTALL_RPATH "$ORIGIN")
  endif()
  # runtime libraries to bundle with the module. note all install
  # rules here are in component 'pynari', which is the only one the
  # wheel build installs (see pyproject.toml) - so that, eg, an
  # embedded barney's own install rules don't end up in the wheel
  set(PYNARI_PIP_RUNTIME_DEPS anari::anari)
  if (NOT PYNARI_EMBED_BARNEY)
    list(APPEND PYNARI_PIP_RUNTIME_DEPS
      barney::barney
      barney::anari_library_barney)
  endif()
  # (note COMPONENT only applies to the artifact kind it follows, so
  # it has to be given for each of them)
  install(
    IMPORTED_RUNTIME_ARTIFACTS ${PYNARI_PIP_RUNTIME_DEPS}
    LIBRARY DESTINATION ${CMAKE_INSTALL_PREFIX}/pynari COMPONENT pynari
    RUNTIME DESTINATION ${CMAKE_INSTALL_PREFIX}/pynari COMPONENT pynari
    )
  install(
    TARGETS pynari
    LIBRARY DESTINATION ${CMAKE_INSTALL_PREFIX}/pynari COMPONENT pynari
    RUNTIME DESTINATION ${CMAKE_INSTALL_PREFIX}/pynari COMPONENT pynari
    ARCHIVE DESTINATION ${CMAKE_INSTALL_PREFIX}/pynari COMPONENT pynari
    )
  # note(iw): the reason we store this as 'becomes.__init__.py' in the
  # source tree is because we want this file to be 'recognized' by
  # python _only_ when installed through a pip package. If it is
  # called __init__.py in the source tree, python will try to call it
  # even if we run on a local build that's not a pip package, which
  # will fail.
  install(
    FILES becomes.__init__.py
    RENAME __init__.py
    # $(install_dir)/<packagename(=pynari)>/__init__.py
    DESTINATION ${CMAKE_INSTALL_PREFIX}/pynari
    COMPONENT pynari
    )
else()
  include(GNUInstallDirs)
  install(
    IMPORTED_RUNTIME_ARTIFACTS pynari
    
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
 #   NAMELINK_SKIP
    # on Windows put the dlls into bin
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    # ... and the import lib into the devel package
#    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  )
  install(
    TARGETS pynari
#    NAMELINK_SKIP
    # on Windows put the dlls into bin
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    # ... and the import lib into the devel package
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    )
endif()
