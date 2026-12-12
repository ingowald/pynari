// ======================================================================== //
// Copyright 2024++ Ingo Wald                                               //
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

#include "pynari/Context.h"
#include "pynari/Camera.h"
#include "pynari/Renderer.h"
#include "pynari/Surface.h"
#include "pynari/Material.h"
#include "pynari/Light.h"
#include "pynari/Sampler.h"
#include "pynari/World.h"
#include "pynari/Frame.h"
#include "pynari/Group.h"
#include "pynari/Geometry.h"
#include "pynari/Instance.h"
#include "pynari/Array.h"
#include "pynari/SpatialField.h"
#include "pynari/Volume.h"
#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif
#include <algorithm>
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

  bool readDebugEnvVar()
  {
    char *flag = getenv("PYNARI_DBG");
    if (!flag)
      flag = getenv("PYNARI_LOG_LEVEL");
    if (!flag)
      return false;
    return std::stoi(flag);
  }

  bool logging_enabled()
  {
    static bool cachedValue = readDebugEnvVar();
    return cachedValue;
  }

  /*! whether the given library name means "the default device" */
  static bool isDefaultLibName(const std::string &libName)
  {
    return libName == "default" || libName == "<default>";
  }

  /*! whether a device for given library name should come from the
      statically embedded barney: only if the app asked for the
      default device, and did not explicitly select a library via
      ANARI_LIBRARY */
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

  anari::Library loadLibrary(std::string libName)
  {
    libName = resolveLibName(libName);
    if (logging_enabled())
      std::cout << OWL_TERMINAL_LIGHT_GREEN
                << "#pynari: looking for _system_ installed ANARI device '"
                << libName << "'" << OWL_TERMINAL_DEFAULT << std::endl;
    anari::Library library = anari::loadLibrary(libName.c_str(), statusFunc);
    if (!library)
      throw std::runtime_error("pynari: could not load anari library '" +
                               libName + "'");
    return library;
  }

  /*! creates a device; if initializers are given (as a dict of
      name:(type,value)), uses anariNewInitializedDevice() */
  std::pair<anari::Library, anari::Device>
  createDevice(const std::string &libName, const std::string &devName,
               const py::dict &initializers)
  {
#if PYNARI_EMBED_BARNEY
    if (useEmbeddedBarney(libName)) {
      anari::Device _device = createEmbeddedBarneyDevice(devName);
      if (!initializers.empty()) {
        // without a library there's no anariNewInitializedDevice(), so
        // set initializers as regular device parameters instead
        try {
          for (auto item : initializers) {
            py::tuple typeAndValue = item.second.cast<py::tuple>();
            if (typeAndValue.size() != 2)
              throw std::runtime_error("#pynari: device initializers have "
                                       "to be given as {name: (type, value)}");
            setParameterGeneric(_device, _device,
                                item.first.cast<std::string>().c_str(),
                                typeAndValue[0].cast<int>(), typeAndValue[1]);
          }
          anariCommitParameters(_device, _device);
        } catch (...) {
          anari::release(_device, _device);
          throw;
        }
      }
      return {nullptr, _device};
    }
#endif
    anari::Library library = loadLibrary(libName);
    anari::Device _device = 0;
    try {
      if (initializers.empty()) {
        _device = anari::newDevice(library, devName.c_str());
      } else {
        std::vector<std::string> names;
        std::vector<std::string> strings;
        std::vector<std::vector<uint8_t>> values;
        names.reserve(initializers.size());
        strings.reserve(initializers.size());
        values.reserve(initializers.size());
        std::vector<ANARIParameterValue> params;
        for (auto item : initializers) {
          py::tuple typeAndValue = item.second.cast<py::tuple>();
          if (typeAndValue.size() != 2)
            throw std::runtime_error("#pynari: device initializers have to "
                                     "be given as {name: (type, value)}");
          names.push_back(item.first.cast<std::string>());
          anari::DataType type = typeAndValue[0].cast<int>();
          const void *value = nullptr;
          if (type == ANARI_STRING) {
            strings.push_back(typeAndValue[1].cast<std::string>());
            value = strings.back().c_str();
          } else {
            values.push_back(toAnariBytes(type, typeAndValue[1]));
            value = values.back().data();
          }
          params.push_back({names.back().c_str(), type, value});
        }
        params.push_back({nullptr, ANARI_UNKNOWN, nullptr});
        _device =
            anariNewInitializedDevice(library, devName.c_str(), params.data());
      }
      if (!_device)
        throw std::runtime_error("pynari: could not create anari device '" +
                                 devName + "'");
    } catch (...) {
      // don't leak the library if we could not create a device from it
      anari::unloadLibrary(library);
      throw;
    }
    return {library, _device};
  }

  std::vector<std::string> getDeviceSubtypes(const std::string &libName)
  {
    if (useEmbeddedBarney(libName))
      return {"default"};
    anari::Library library = loadLibrary(libName);
    std::vector<std::string> ret;
    const char **list = anariGetDeviceSubtypes(library);
    if (list)
      while (*list)
        ret.push_back(*list++);
    anari::unloadLibrary(library);
    return ret;
  }

  std::vector<std::string> getDeviceExtensions(const std::string &libName,
                                               const std::string &devName)
  {
#if PYNARI_EMBED_BARNEY
    if (useEmbeddedBarney(libName)) {
      // no library to ask, so ask (a temporary) device instead
      anari::Device device = createEmbeddedBarneyDevice(devName);
      std::vector<std::string> ret;
      const char **list = nullptr;
      if (anariGetProperty(device, device, "extension", ANARI_STRING_LIST,
                           &list, sizeof(list), ANARI_WAIT) &&
          list)
        while (*list)
          ret.push_back(*list++);
      anari::release(device, device);
      return ret;
    }
#endif
    anari::Library library = loadLibrary(libName);
    std::vector<std::string> ret;
    const char **list = anariGetDeviceExtensions(library, devName.c_str());
    if (list)
      while (*list)
        ret.push_back(*list++);
    anari::unloadLibrary(library);
    return ret;
  }

  Context::Context(const std::string &explicitLibName,
                   const std::string &subName, const py::dict &initializers)
  {
    auto libAndDevice = createDevice(explicitLibName, subName, initializers);
    this->device =
        std::make_shared<Device>(libAndDevice.first, libAndDevice.second);
  }

  Context::~Context()
  {
    /* IW - IMPORTANT: explicitly do NOT destroy the actual anari
       device itself, not should we tell that device to release the
       obejcts it still owns, because the python app may still
       actively use some of the objects it created even if the device
       object that crated them already went out of scope and got
       garbage collected (which is exactly what happened to get us to
       where we are right now). Instead, we only release the
       shared_ptr: this will _allow_ the actual device object to die
       if nobody else still needs it, but this keeps it alive if any
       other object is still alive (because that object would itself
       have a shared-ptr to the device object); if _if_ there are any
       objects still alive they always have a valid device object to
       work on
    */
    device = {};
  }

  std::shared_ptr<Object> Context::newObject(const std::string &objectType,
                                             const std::string &subtype)
  {
    switch (objectTypeFromName(objectType)) {
    case ANARI_CAMERA: return newCamera(subtype);
    case ANARI_FRAME: return newFrame();
    case ANARI_GEOMETRY: return newGeometry(subtype);
    case ANARI_GROUP: return newGroup(py::list());
    case ANARI_INSTANCE: return newInstance(subtype);
    case ANARI_LIGHT: return newLight(subtype);
    case ANARI_MATERIAL: return newMaterial(subtype);
    case ANARI_RENDERER: return newRenderer(subtype);
    case ANARI_SURFACE: return newSurface();
    case ANARI_SAMPLER: return newSampler(subtype);
    case ANARI_SPATIAL_FIELD: return newSpatialField(subtype);
    case ANARI_VOLUME: return newVolume(subtype);
    case ANARI_WORLD: return newWorld();
    default:
      return std::make_shared<GenericObject>(device, objectType, subtype);
    }
  }

  std::shared_ptr<World> Context::newWorld()
  {
    return std::make_shared<World>(device);
  }

  std::shared_ptr<Frame> Context::newFrame()
  {
    return std::make_shared<Frame>(device);
  }

  std::shared_ptr<Geometry> Context::newGeometry(const std::string &type)
  {
    return std::make_shared<Geometry>(device, type);
  }

  std::shared_ptr<Instance> Context::newInstance(const std::string &type)
  {
    return std::make_shared<Instance>(device, type);
  }

  std::shared_ptr<Renderer> Context::newRenderer(const std::string &type)
  {
    return std::make_shared<Renderer>(device, type);
  }

  std::shared_ptr<Camera> Context::newCamera(const std::string &type)
  {
    return std::make_shared<Camera>(device, type);
  }

  std::shared_ptr<Surface> Context::newSurface()
  {
    return std::make_shared<Surface>(device);
  }

  std::shared_ptr<Volume> Context::newVolume(const std::string &type)
  {
    return std::make_shared<Volume>(device, type);
  }

  std::shared_ptr<SpatialField>
  Context::newSpatialField(const std::string &type)
  {
    return std::make_shared<SpatialField>(device, type);
  }

  std::shared_ptr<Material> Context::newMaterial(const std::string &type)
  {
    return std::make_shared<Material>(device, type);
  }

  std::shared_ptr<Sampler> Context::newSampler(const std::string &type)
  {
    return std::make_shared<Sampler>(device, type);
  }

  std::shared_ptr<Light> Context::newLight(const std::string &type)
  {
    return std::make_shared<Light>(device, type);
  }

  std::shared_ptr<Array> Context::newArray_objects(int type,
                                                   const py::list &list)
  {
    static bool warned = false;
    if (warned == false) {
      std::cout << "#pynari: this python app using pynari just called "
                   "Object::newArray()\n"
                << "#pynari: due to some changes in the ANARI SDK these calls "
                   "are now (starting\n"
                << "#pynari: with v0.15) any such call should now be replaced "
                   "with either\n"
                << "#pynari: newArray1D, newArray2D, or newArray3D,\n"
                << "#pynari: depending on what dimensionality the underlying "
                   "array is\n"
                << "#pynari: supposed to be. I'm trying my best to figure this "
                   "out, but\n"
                << "#pynari: the better way would be for the app to swtich to "
                   "the new\n"
                << "#pynari: intended behavior.\n";
      warned = true;
    }
    return newArray1D_objects(type, list);
  }

  std::shared_ptr<Array> Context::newArray1D_objects(int type,
                                                     const py::list &list)
  {
    if (!isListOfObjects(list, (anari::DataType)type))
      return device->newArray1D(type, listToNumpy(list));
    std::vector<Object::SP> objects;
    for (auto item : list) {
      Object::SP object = item.cast<Object::SP>();
      assert(object);
      objects.push_back(object);
    }
    return std::make_shared<Array>(device, (anari::DataType)type, objects);
  }

  std::shared_ptr<Array> Context::newArray2D_list(int type,
                                                  const py::list &list)
  {
    if (isListOfObjects(list, (anari::DataType)type))
      throw std::runtime_error("#pynari: arrays of objects can only be 1D");
    return device->newArray2D(type, listToNumpy(list));
  }

  std::shared_ptr<Array> Context::newArray3D_list(int type,
                                                  const py::list &list)
  {
    if (isListOfObjects(list, (anari::DataType)type))
      throw std::runtime_error("#pynari: arrays of objects can only be 1D");
    return device->newArray3D(type, listToNumpy(list));
  }

  std::shared_ptr<Group> Context::newGroup(const py::list &list)
  {
    return std::make_shared<Group>(device, list);
  }

  std::shared_ptr<Array> Context::newArray(int type, const py::buffer &buffer)
  {
    return device->newArray(type, buffer);
  }

  std::shared_ptr<Array> Context::newArray1D(int type, const py::buffer &buffer)
  {
    return device->newArray1D(type, buffer);
  }

  std::shared_ptr<Array> Context::newArray2D(int type, const py::buffer &buffer)
  {
    return device->newArray2D(type, buffer);
  }

  std::shared_ptr<Array> Context::newArray3D(int type, const py::buffer &buffer)
  {
    return device->newArray3D(type, buffer);
  }

  std::shared_ptr<Context> createContext(const std::string &libName,
                                         const std::string &subName,
                                         const py::dict &initializers)
  {
    return std::make_shared<Context>(libName, subName, initializers);
  }

  /*! allows to query whether the user has already explicitly called
    contextDestroy. if so, any releases of handles are no longer
    valid because whatever they may have pointed to inside the
    (owl-)context is already dead */
  bool Context::alive()
  {
    return (bool)device;
  }

  /*! this gets called if - and only if - the python app calls
      anariDevice.release(). If so this will go over all the pynari
      object still alive at this moment, and force-release their
      anari handles (the pynari wrapper objects themselves are
      refcoutned by python and may thus stay alive for a while
      longer) */
  void Context::releaseFromApp()
  {
    assert(device && "device already released - app has called release() twice "
                     "on tsame device?");
    device->releaseFromApp();
    device = {};
  }

  std::map<std::string /*desc*/, py::object>
  Context::getParameterInfo(int type, const std::string &subType,
                            const std::string &paramName, int paramType)
  {
    std::map<std::string /*desc*/, py::object> ret;

    const char *pDesc = (const char *)anariGetParameterInfo(
        device->handle, type, subType.c_str(), paramName.c_str(), paramType,
        "description", ANARI_STRING);

    std::string desc = pDesc;
    py::object descObj = py::cast(desc);
    ret["description"] = descObj;

    const bool *pReqd = (const bool *)anariGetParameterInfo(
        device->handle, type, subType.c_str(), paramName.c_str(), paramType,
        "required", ANARI_BOOL);
    ret["required"] = py::cast(*pReqd);

    return ret;
  }


  std::map<std::string /*desc*/, py::object>
  Context::getObjectInfo(int type, const std::string &subtype)
  {
    std::map<std::string, py::object> ret;

    // ------------------------------------------------------------------
    const char *pDesc = (const char *)anariGetObjectInfo(
        device->handle, type, subtype.c_str(), "description", ANARI_STRING);
    std::string desc = pDesc;
    py::object descObj = py::cast(desc);
    ret["description"] = descObj;

    // ------------------------------------------------------------------
    const ANARIParameter *p = (const ANARIParameter *)anariGetObjectInfo(
        device->handle, type, subtype.c_str(), "parameter",
        ANARI_PARAMETER_LIST);
#if 1
    std::vector<py::object> params; // = { "a","b" };
    if (p)
      while (p->name) {
        std::map<std::string, py::object> paramFields;
        // params.push_back(p->name);
        paramFields["name"] = py::cast(std::string(p->name));
        paramFields["type"] = py::cast((int)p->type);
        paramFields["type_name"] = py::cast(to_string(p->type));
        params.push_back(py::cast(paramFields));
        p++;
      };
#else
    std::vector<std::string> params; // = { "a","b" };
    if (p)
      while (p->name) {
        params.push_back(p->name);
        p++;
      };
#endif
    py::object paramsObj = py::cast(params);
    ret["parameters"] = paramsObj;

    return ret;
  }

  std::vector<std::string> Context::getObjectSubtypes(int type)
  {
    std::vector<std::string> vec;
    const char **ret = anariGetObjectSubtypes(device->handle, type);
    if (ret)
      while (*ret)
        vec.push_back(*ret++);
    return vec;
  }

  static void throwIfDeviceReleased(const Device::SP &device)
  {
    if (!device || !device->handle)
      throw std::runtime_error("#pynari: device has already been released");
  }

  void Context::set_generic(const char *name, int type, const py::object &value)
  {
    throwIfDeviceReleased(device);
    setParameterGeneric(device->handle, device->handle, name,
                        (anari::DataType)type, value);
  }

  void Context::unsetParameter(const char *name)
  {
    throwIfDeviceReleased(device);
    anariUnsetParameter(device->handle, device->handle, name);
  }

  void Context::unsetAllParameters()
  {
    throwIfDeviceReleased(device);
    anariUnsetAllParameters(device->handle, device->handle);
  }

  py::object Context::getProperty(const std::string &name, int type,
                                  int waitMask)
  {
    throwIfDeviceReleased(device);
    return queryProperty(device->handle, device->handle, name,
                         (anari::DataType)type, waitMask);
  }

  static void throwIfNoLibrary(const Device::SP &device)
  {
    if (!device->library)
      throw std::runtime_error("#pynari: this device was not loaded from an "
                               "anari library (it is the embedded barney "
                               "device), so it cannot load modules");
  }

  void Context::loadModule(const std::string &name)
  {
    throwIfDeviceReleased(device);
    throwIfNoLibrary(device);
    anari::loadModule(device->library, name.c_str());
  }

  void Context::unloadModule(const std::string &name)
  {
    throwIfDeviceReleased(device);
    throwIfNoLibrary(device);
    anari::unloadModule(device->library, name.c_str());
  }

  void Context::commit()
  {
    anariCommitParameters(device->handle, device->handle);
  }

}
