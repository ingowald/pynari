// ======================================================================== //
// Copyright 2026 Ingo Wald                                                 //
//                                                                          //
// Licensed under the Apache License, Version 2.0 (the "License");          //
// you may not use this file except in compliance with the License.         //
// You may obtain a copy of the License at                                  //
//                                                                          //
//     http://www.apache.org/licenses/LICENSE-2.0                           //
//                                                                          //
// Unless required by applicable law or agreed to in writing, software      //
// distributed under the License is distributed on an "AS IS" BASIS,        //
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. //
// See the License for the specific language governing permissions and      //
// limitations under the License.                                           //
// ======================================================================== //

#include "pynari/Library.h"
#include "pynari/Context.h"
#include <map>
#include <set>
#ifdef PYNARI_HAVE_CUDA
#include <cuda_runtime.h>
#endif

#define DEFAULT_DEVICE "barney"

#if PYNARI_EMBED_BARNEY
#include "pynari/embeddedBarney.h"
#include <anari/backend/LibraryImpl.h>
/* entry points of the statically linked barney devices: each backend
   provides an extern-C device factory, and (in its own backend
   namespace) the barney API's physical device count and usability
   check */
#define PYNARI_DECLARE_BARNEY_BACKEND(backend)                                 \
  extern "C" void *createDevice_barney_##backend(ANARILibrary, const char *);  \
  namespace barney_##backend                                                   \
  {                                                                            \
    int bnPhysicalDeviceCount();                                               \
    const char *bnUnusableReason();                                            \
  }
PYNARI_FOR_EACH_EMBEDDED_BARNEY_BACKEND(PYNARI_DECLARE_BARNEY_BACKEND)
#undef PYNARI_DECLARE_BARNEY_BACKEND
#endif

namespace pynari {

  bool logging_enabled();

  static void statusFunc(const void * /*userData*/, ANARIDevice /*device*/,
                         ANARIObject source, ANARIDataType /*sourceType*/,
                         ANARIStatusSeverity severity, ANARIStatusCode /*code*/,
                         const char *message)
  {
    if (severity == ANARI_SEVERITY_FATAL_ERROR) {
      fprintf(stderr, "[FATAL][%p] %s\n", source, message);
      std::exit(1);
    } else if (severity == ANARI_SEVERITY_ERROR) {
      fprintf(stderr, "[ERROR][%p] %s\n", source, message);
#ifndef NDEBUG
    } else if (severity == ANARI_SEVERITY_DEBUG) {
      fprintf(stderr, "[DEBUG ][%p] %s\n", source, message);
    } else if (severity == ANARI_SEVERITY_WARNING) {
      fprintf(stderr, "[WARN ][%p] %s\n", source, message);
    } else if (severity == ANARI_SEVERITY_PERFORMANCE_WARNING) {
      fprintf(stderr, "[PERF ][%p] %s\n", source, message);
#endif
    }
    // Ignore INFO/DEBUG messages
  }

  bool has_cuda_capable_gpu()
  {
#if PYNARI_HAVE_CUDA
    int numGPUs = 0;
    cudaGetDeviceCount(&numGPUs);
    return numGPUs;
#endif
    return false;
  }

  bool has_gpu()
  {
#if PYNARI_EMBED_BARNEY
    struct Backend {
      std::string name;
      int (*physicalDeviceCount)();
    };
#define PYNARI_BARNEY_BACKEND_ENTRY(backend)                                   \
  {#backend, barney_##backend::bnPhysicalDeviceCount},
    const Backend backends[] = {
        PYNARI_FOR_EACH_EMBEDDED_BARNEY_BACKEND(PYNARI_BARNEY_BACKEND_ENTRY)};
#undef PYNARI_BARNEY_BACKEND_ENTRY
    for (const Backend &backend : backends) {
      if (backend.name == "cpu")
        continue;
      try {
        if (backend.physicalDeviceCount() > 0)
          return true;
      } catch (const std::exception &) {
        // (eg, no driver for this backend)
      }
    }
#endif
    return has_cuda_capable_gpu();
  }

  /*! whether the given library name means "the default device" */
  static bool isDefaultLibName(const std::string &libName)
  {
    return libName == "default" || libName == "<default>";
  }

  /*! whether the given library name refers to the statically embedded
      barney: only 'default' does, and only if ANARI_LIBRARY does not
      select another one. Any other name, including 'barney', always is
      an installed library */
  static bool useEmbeddedBarney(const std::string &libName)
  {
#if PYNARI_EMBED_BARNEY
    return isDefaultLibName(libName) && getenv("ANARI_LIBRARY") == nullptr;
#else
    return false;
#endif
  }

#if PYNARI_EMBED_BARNEY
  /*! a minimal, never-unloaded stand-in for the anari library the
      embedded barney devices would normally get created from: anari
      devices need a library (eg, to get their default status
      callback from), but the embedded ones don't come from one */
  struct EmbeddedBarneyLibrary : public anari::LibraryImpl {
    EmbeddedBarneyLibrary()
      : anari::LibraryImpl(nullptr, statusFunc, nullptr)
    {}
    // devices get created by pynari directly, not through the library
    ANARIDevice newDevice(const char *) override { return nullptr; }
    const char **getDeviceExtensions(const char *) override { return nullptr; }
  };

  static ANARILibrary embeddedBarneyLibrary()
  {
    // deliberately never deleted, so it outlives all devices
    static EmbeddedBarneyLibrary *library = new EmbeddedBarneyLibrary;
    return library->this_library();
  }

  /*! creates a device from the first embedded barney backend that
      can create one on this machine (eg, optix if there's a GPU,
      else cpu) */
  static anari::Device createEmbeddedBarneyDevice(const std::string &subtype)
  {
    // barney itself ignores subtypes it does not know; but apps that ask
    // for, eg, 'mpi' must not silently get a device that can't do that
    if (subtype != "default")
      throw std::runtime_error(
          "#pynari: the barney that is built into pynari has no device "
          "subtype '" +
          subtype +
          "', only 'default'. Other subtypes require an installed library, "
          "eg, newDevice('barney','" +
          subtype + "')");
    struct Backend {
      const char *name;
      void *(*createDevice)(ANARILibrary, const char *);
      int (*physicalDeviceCount)();
      const char *(*unusableReason)();
    };
#define PYNARI_BARNEY_BACKEND_ENTRY(backend)                                   \
  {#backend, createDevice_barney_##backend,                                    \
   barney_##backend::bnPhysicalDeviceCount,                                    \
   barney_##backend::bnUnusableReason},
    const Backend backends[] = {
        PYNARI_FOR_EACH_EMBEDDED_BARNEY_BACKEND(PYNARI_BARNEY_BACKEND_ENTRY)};
#undef PYNARI_BARNEY_BACKEND_ENTRY
    // always tell users when a backend gets skipped, as the next one
    // may be a lot slower - but only once, not for every device
    static std::set<std::string> alreadyWarned;
    auto skip = [](const Backend &backend, const std::string &reason) {
      if (alreadyWarned.insert(backend.name).second)
        std::cerr << "#pynari: WARNING: not using barney's '" << backend.name
                  << "' backend: " << reason << std::endl;
    };
    for (const Backend &backend : backends) {
      try {
        // has to come first: where this reports a problem, using the
        // backend may terminate the process
        if (const char *reason = backend.unusableReason()) {
          skip(backend, reason);
          continue;
        }
        if (backend.physicalDeviceCount() < 1) {
          skip(backend, "found no usable devices");
          continue;
        }
        void *device =
            backend.createDevice(embeddedBarneyLibrary(), subtype.c_str());
        if (!device) {
          skip(backend, "could not create a device");
          continue;
        }
        if (logging_enabled())
          std::cout << OWL_TERMINAL_LIGHT_GREEN
                    << "#pynari: created embedded barney device (backend '"
                    << backend.name << "')" << OWL_TERMINAL_DEFAULT
                    << std::endl;
        return (anari::Device)device;
      } catch (const std::exception &e) {
        skip(backend, e.what());
      }
    }
    throw std::runtime_error("#pynari: none of the embedded barney backends "
                             "could create a device on this machine (set "
                             "ANARI_LIBRARY to use a different device)");
  }
#endif

  std::string resolveLibName(std::string libName)
  {
    if (isDefaultLibName(libName)) {
      char *envLib = getenv("ANARI_LIBRARY");
      libName = envLib ? envLib : DEFAULT_DEVICE;
    }
    return libName;
  }

  static std::vector<std::string> toVector(const char *const *list)
  {
    std::vector<std::string> ret;
    if (list)
      while (*list)
        ret.push_back(*list++);
    return ret;
  }

  /*! splits a device initializer's '(type,value)' */
  static std::pair<anari::DataType, py::object>
  parseInitializer(const py::handle &typeAndValue)
  {
    py::tuple tuple = typeAndValue.cast<py::tuple>();
    if (tuple.size() != 2)
      throw std::runtime_error("#pynari: device initializers have to be given "
                               "as {name: (type, value)}");
    return {(anari::DataType)tuple[0].cast<int>(), tuple[1]};
  }

  /*! loads given anari library, or returns the already loaded one.
      Libraries never get unloaded: that gains very little, but crashes
      if a backend still has threads running in the code that gets
      unloaded (as helide can, with its TBB worker threads) */
  static anari::Library loadLibrary(const std::string &name)
  {
    static std::map<std::string, anari::Library> alreadyLoaded;
    auto it = alreadyLoaded.find(name);
    if (it != alreadyLoaded.end())
      return it->second;
    if (logging_enabled())
      std::cout << OWL_TERMINAL_LIGHT_GREEN
                << "#pynari: looking for _system_ installed ANARI library '"
                << name << "'" << OWL_TERMINAL_DEFAULT << std::endl;
    anari::Library handle = anari::loadLibrary(name.c_str(), statusFunc);
    if (!handle)
      throw std::runtime_error("pynari: could not load anari library '" + name +
                               "'");
    alreadyLoaded[name] = handle;
    return handle;
  }

  Library::Library(const std::string &libName)
    : name(resolveLibName(libName)),
      embedded(useEmbeddedBarney(libName))
  {
    if (!embedded)
      handle = loadLibrary(name);
  }

  void Library::release()
  {
    if (released)
      throw std::runtime_error(
          "#pynari: python app release()'d the same library twice.");
    released = true;
  }

  void Library::throwIfReleased() const
  {
    if (released)
      throw std::runtime_error("#pynari: library has already been released");
  }

  anari::Device Library::createDevice(const std::string &subtype,
                                      const py::dict &initializers)
  {
#if PYNARI_EMBED_BARNEY
    if (embedded) {
      anari::Device device = createEmbeddedBarneyDevice(subtype);
      if (!initializers.empty()) {
        // without a library there's no anariNewInitializedDevice(), so
        // set initializers as regular device parameters instead
        try {
          for (auto item : initializers) {
            auto typeAndValue = parseInitializer(item.second);
            setParameterGeneric(device, device,
                                item.first.cast<std::string>().c_str(),
                                typeAndValue.first, typeAndValue.second);
          }
          anariCommitParameters(device, device);
        } catch (...) {
          anari::release(device, device);
          throw;
        }
      }
      return device;
    }
#endif
    anari::Device device = 0;
    if (initializers.empty()) {
      device = anari::newDevice(handle, subtype.c_str());
    } else {
      std::vector<std::string> names;
      std::vector<std::string> strings;
      std::vector<std::vector<uint8_t>> values;
      names.reserve(initializers.size());
      strings.reserve(initializers.size());
      values.reserve(initializers.size());
      std::vector<ANARIParameterValue> params;
      for (auto item : initializers) {
        auto typeAndValue = parseInitializer(item.second);
        names.push_back(item.first.cast<std::string>());
        const anari::DataType type = typeAndValue.first;
        const void *value = nullptr;
        if (type == ANARI_STRING) {
          strings.push_back(typeAndValue.second.cast<std::string>());
          value = strings.back().c_str();
        } else {
          values.push_back(toAnariBytes(type, typeAndValue.second));
          value = values.back().data();
        }
        params.push_back({names.back().c_str(), type, value});
      }
      params.push_back({nullptr, ANARI_UNKNOWN, nullptr});
      device =
          anariNewInitializedDevice(handle, subtype.c_str(), params.data());
    }
    if (!device)
      throw std::runtime_error("pynari: could not create anari device '" +
                               subtype + "' from library '" + name + "'");
    return device;
  }

  std::shared_ptr<Context> Library::newDevice(const std::string &subtype,
                                              const py::dict &initializers)
  {
    throwIfReleased();
    anari::Device device = createDevice(subtype, initializers);
    return std::make_shared<Context>(
        std::make_shared<Device>(shared_from_this(), device));
  }

  std::vector<std::string> Library::getDeviceSubtypes()
  {
    throwIfReleased();
    if (embedded)
      return {"default"};
    return toVector(anariGetDeviceSubtypes(handle));
  }

  std::vector<std::string>
  Library::getDeviceExtensions(const std::string &subtype)
  {
    throwIfReleased();
#if PYNARI_EMBED_BARNEY
    if (embedded) {
      // no library to ask, so ask (a temporary) device instead
      anari::Device device = createEmbeddedBarneyDevice(subtype);
      const char **list = nullptr;
      if (!anariGetProperty(device, device, "extension", ANARI_STRING_LIST,
                            &list, sizeof(list), ANARI_WAIT))
        list = nullptr;
      std::vector<std::string> ret = toVector(list);
      anari::release(device, device);
      return ret;
    }
#endif
    return toVector(anariGetDeviceExtensions(handle, subtype.c_str()));
  }

  void Library::throwIfNoModules() const
  {
    if (embedded)
      throw std::runtime_error(
          "#pynari: the embedded barney library cannot load modules");
  }

  void Library::loadModule(const std::string &moduleName)
  {
    throwIfNoModules();
    anari::loadModule(handle, moduleName.c_str());
  }

  void Library::unloadModule(const std::string &moduleName)
  {
    throwIfNoModules();
    anari::unloadModule(handle, moduleName.c_str());
  }

  std::shared_ptr<Library> newLibrary(const std::string &libName)
  {
    return std::make_shared<Library>(libName);
  }

  std::shared_ptr<Context> newDevice(const std::string &libName,
                                     const std::string &subtype,
                                     const py::dict &initializers)
  {
    return newLibrary(libName)->newDevice(subtype, initializers);
  }

  std::vector<std::string> getDeviceSubtypes(const std::string &libName)
  {
    return newLibrary(libName)->getDeviceSubtypes();
  }

  std::vector<std::string> getDeviceExtensions(const std::string &libName,
                                               const std::string &subtype)
  {
    return newLibrary(libName)->getDeviceExtensions(subtype);
  }

}
