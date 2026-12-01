// ======================================================================== //
// Copyright 2024 Ingo Wald                                                 //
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

#pragma once

#include "pynari/common.h"
#include "pynari/Object.h"

namespace pynari {

#ifdef NDEBUG
  static const bool verbose = false;
#else
  static const bool verbose = true;
#endif

  struct Camera;
  struct Renderer;
  struct Surface;
  struct World;
  struct Frame;
  struct Group;
  struct Instance;
  struct Geometry;
  struct Array;
  struct Material;
  struct Light;
  struct SpatialField;
  struct Volume;
  struct Sampler;

  /*! the context is JSUT the python handle to the device - the way
      through which the python code can create objects, etc, but
      created objects themselves should only ever refernce or use the
      'Device' class, not this context */
  struct Context {
    typedef std::shared_ptr<Context> SP;
    
    Context(const std::string &libName, const std::string &subName,
            const py::dict &initializers = py::dict());
    
    virtual ~Context();

    static SP create(const std::string &libName, const std::string &devName);

    /*! generic anariNewObject(); for core object types this
        returns the matching pynari object type (eg, a Geometry),
        for all other types a GenericObject */
    std::shared_ptr<Object> newObject(const std::string &objectType,
                                      const std::string &subtype);
    std::shared_ptr<World> newWorld();
    std::shared_ptr<Group> newGroup(const py::list &list);
    // std::shared_ptr<Group> newGroup(const py::list &list);
    std::shared_ptr<Frame> newFrame();
    std::shared_ptr<Geometry> newGeometry(const std::string &type); 
    std::shared_ptr<Instance> newInstance(const std::string &type);
    std::shared_ptr<Camera> newCamera(const std::string &type);
    std::shared_ptr<Renderer> newRenderer(const std::string &type);
    std::shared_ptr<Surface> newSurface();
    std::shared_ptr<SpatialField> newSpatialField(const std::string &type);
    std::shared_ptr<Volume> newVolume(const std::string &type);
    std::shared_ptr<Sampler> newSampler(const std::string &type);
    std::shared_ptr<Array> newArray(int type, const py::buffer &buffer);
    std::shared_ptr<Array> newArray1D(int type, const py::buffer &buffer);
    std::shared_ptr<Array> newArray2D(int type, const py::buffer &buffer);
    std::shared_ptr<Array> newArray3D(int type, const py::buffer &buffer);
    std::shared_ptr<Array> newArray_objects(int type,
                                            const py::list &list); 
    std::shared_ptr<Array> newArray1D_objects(int type,
                                            const py::list &list);
    std::shared_ptr<Array> newArray2D_list(int type, const py::list &list);
    std::shared_ptr<Array> newArray3D_list(int type, const py::list &list);
    std::shared_ptr<Material> newMaterial(const std::string &type);
    std::shared_ptr<Light> newLight(const std::string &type);

    std::vector<std::string> getObjectSubtypes(int type);
    
    std::map<std::string/*desc*/,py::object>
    getObjectInfo(int type, const std::string &subtype);
    
    std::map<std::string/*desc*/,py::object>
    getParameterInfo(int type, const std::string &subtype,
                     const std::string &paramName, int paramType);
    
    /*! allows to query whether the user has already explicitly called
      contextDestroy. if so, any releases of handles are no longer
      valid because whatever they may have pointed to inside the
      (owl-)context is already dead */
    bool alive();

    // void destroy();

    /*! DEVICE setparamter ... */
    void set_ulong(const char *name,
                   int type,
                   uint64_t v);
    /*! DEVICE setParameter for any (non-object) type */
    void set_generic(const char *name, int type, const py::object &value);
    void unsetParameter(const char *name);
    void unsetAllParameters();
    py::object getProperty(const std::string &name, int type, int waitMask);
    void loadModule(const std::string &name);
    void unloadModule(const std::string &name);
    void commit();

    /*! this gets called if - and only if - the python app calls
      anariDevice.release(). If so this will go over all the pynari
      object still alive at this moment, and force-release their
      anari handles (the pynari wrapper objects themselves are
      refcoutned by python and may thus stay alive for a while
      longer) */
    void releaseFromApp();
    
    Device::SP device;
    std::mutex mutex;
  };

  std::shared_ptr<Context> createContext(const std::string &libName,
					 const std::string &devName="default",
                                         const py::dict &initializers
                                         = py::dict());
  /*! anariGetDeviceSubtypes() for the given library */
  std::vector<std::string> getDeviceSubtypes(const std::string &libName);
  /*! anariGetDeviceExtensions() for given library and device subtype */
  std::vector<std::string> getDeviceExtensions(const std::string &libName,
                                               const std::string &devName);
}
