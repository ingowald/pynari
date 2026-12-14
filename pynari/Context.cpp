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

namespace pynari {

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

  Context::Context(const Device::SP &device)
    : device(device)
  {}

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

  /*! ANARI info queries return null for anything the device does not
      know, or has no info on; in python that's 'None' */
  static py::object stringOrNone(const char *s)
  {
    if (!s)
      return py::none();
    return py::cast(std::string(s));
  }

  std::map<std::string /*desc*/, py::object>
  Context::getParameterInfo(int type, const std::string &subType,
                            const std::string &paramName, int paramType)
  {
    std::map<std::string /*desc*/, py::object> ret;

    const char *pDesc = (const char *)anariGetParameterInfo(
        device->handle, type, subType.c_str(), paramName.c_str(), paramType,
        "description", ANARI_STRING);

    ret["description"] = stringOrNone(pDesc);

    const bool *pReqd = (const bool *)anariGetParameterInfo(
        device->handle, type, subType.c_str(), paramName.c_str(), paramType,
        "required", ANARI_BOOL);
    ret["required"] = pReqd ? py::object(py::cast(*pReqd)) : py::object(py::none());

    return ret;
  }


  std::map<std::string /*desc*/, py::object>
  Context::getObjectInfo(int type, const std::string &subtype)
  {
    std::map<std::string, py::object> ret;

    // ------------------------------------------------------------------
    const char *pDesc = (const char *)anariGetObjectInfo(
        device->handle, type, subtype.c_str(), "description", ANARI_STRING);
    ret["description"] = stringOrNone(pDesc);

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

  void Context::loadModule(const std::string &name)
  {
    throwIfDeviceReleased(device);
    device->library->loadModule(name);
  }

  void Context::unloadModule(const std::string &name)
  {
    throwIfDeviceReleased(device);
    device->library->unloadModule(name);
  }

  void Context::commit()
  {
    anariCommitParameters(device->handle, device->handle);
  }

}
