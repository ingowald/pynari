// ======================================================================== //
// Copyright 2024-2026 Ingo Wald                                            //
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

#include "pynari/Object.h"
#include "pynari/Context.h"
#include "pynari/Array.h"
#include <cmath>

namespace pynari {

  std::string to_string(anari::DataType type)
  {
    switch(type) {
    case ANARI_DATA_TYPE:      return "ANARI_DATA_TYPE";
    case ANARI_BOOL:           return "ANARI_BOOL";
    case ANARI_STRING:         return "ANARI_STRING";
    case ANARI_OBJECT:         return "ANARI_OBJECT";
    case ANARI_CAMERA:         return "ANARI_CAMERA";
    case ANARI_LIGHT:          return "ANARI_LIGHT";
    case ANARI_ARRAY:          return "ANARI_ARRAY";
    case ANARI_ARRAY1D:        return "ANARI_ARRAY1D";
    case ANARI_ARRAY2D:        return "ANARI_ARRAY2D";
    case ANARI_ARRAY3D:        return "ANARI_ARRAY3D";
    case ANARI_SAMPLER:        return "ANARI_SAMPLER";
    case ANARI_VOLUME:         return "ANARI_VOLUME";
    case ANARI_SPATIAL_FIELD:  return "ANARI_SPATIAL_FIELD";
    case ANARI_WORLD:          return "ANARI_WORLD";
    case ANARI_FLOAT32_MAT3x4: return "ANARI_FLOAT32_MAT3x4"; 
    case ANARI_FLOAT32_MAT4:   return "ANARI_FLOAT32_MAT4"; 
    case ANARI_RENDERER:       return "ANARI_RENDERER";
    case ANARI_GROUP:          return "ANARI_GROUP";
    case ANARI_MATERIAL:       return "ANARI_MATERIAL";
    case ANARI_GEOMETRY:       return "ANARI_GEOMETRY";
    case ANARI_SURFACE:        return "ANARI_SURFACE";
    case ANARI_FLOAT32:        return "ANARI_FLOAT32";
    case ANARI_FLOAT32_VEC2:   return "ANARI_FLOAT32_VEC2";
    case ANARI_FLOAT32_VEC3:   return "ANARI_FLOAT32_VEC3";
    case ANARI_FLOAT32_VEC4:   return "ANARI_FLOAT32_VEC4";
    case ANARI_UINT32:         return "ANARI_UINT32";
    case ANARI_UINT32_VEC2:    return "ANARI_UINT32_VEC2";
    case ANARI_UINT32_VEC3:    return "ANARI_UINT32_VEC3";
    case ANARI_UINT32_VEC4:    return "ANARI_UINT32_VEC4";
    case ANARI_INT32:          return "ANARI_INT32";
    case ANARI_INT32_VEC2:     return "ANARI_INT32_VEC2";
    case ANARI_INT32_VEC3:     return "ANARI_INT32_VEC3";
    case ANARI_INT32_VEC4:     return "ANARI_INT32_VEC4";
      
    case ANARI_UINT64:         return "ANARI_UINT64";
    case ANARI_INT64:          return "ANARI_INT64";
    default: {
      const char *s = anari::toString(type);
      return s ? std::string(s) : ("ANARI type #"+std::to_string((int)type));
    }
    }
  }

  // ------------------------------------------------------------------
  // generic type conversion helpers
  // ------------------------------------------------------------------
  
  enum ScalarKind { SK_INVALID, SK_FLOAT, SK_SINT, SK_UINT };

  static ScalarKind scalarKindOf(anari::DataType type)
  {
    switch (type) {
#define PYNARI_K4(T,K) case T: case T##_VEC2: case T##_VEC3: case T##_VEC4: return K;
      PYNARI_K4(ANARI_INT8,    SK_SINT)
      PYNARI_K4(ANARI_INT16,   SK_SINT)
      PYNARI_K4(ANARI_INT32,   SK_SINT)
      PYNARI_K4(ANARI_INT64,   SK_SINT)
      PYNARI_K4(ANARI_UINT8,   SK_UINT)
      PYNARI_K4(ANARI_UINT16,  SK_UINT)
      PYNARI_K4(ANARI_UINT32,  SK_UINT)
      PYNARI_K4(ANARI_UINT64,  SK_UINT)
      PYNARI_K4(ANARI_FIXED8,  SK_SINT)
      PYNARI_K4(ANARI_FIXED16, SK_SINT)
      PYNARI_K4(ANARI_FIXED32, SK_SINT)
      PYNARI_K4(ANARI_FIXED64, SK_SINT)
      PYNARI_K4(ANARI_UFIXED8, SK_UINT)
      PYNARI_K4(ANARI_UFIXED16,SK_UINT)
      PYNARI_K4(ANARI_UFIXED32,SK_UINT)
      PYNARI_K4(ANARI_UFIXED64,SK_UINT)
      PYNARI_K4(ANARI_FLOAT32, SK_FLOAT)
      PYNARI_K4(ANARI_FLOAT64, SK_FLOAT)
#undef PYNARI_K4
    case ANARI_UFIXED8_RGBA_SRGB:
    case ANARI_UFIXED8_RGB_SRGB:
    case ANARI_UFIXED8_RA_SRGB:
    case ANARI_UFIXED8_R_SRGB:
    case ANARI_UINT64_REGION1:
    case ANARI_UINT64_REGION2:
    case ANARI_UINT64_REGION3:
    case ANARI_UINT64_REGION4:
      return SK_UINT;
    case ANARI_BOOL:
    case ANARI_DATA_TYPE:
    case ANARI_INT32_BOX1:
    case ANARI_INT32_BOX2:
    case ANARI_INT32_BOX3:
    case ANARI_INT32_BOX4:
      return SK_SINT;
    case ANARI_FLOAT32_BOX1:
    case ANARI_FLOAT32_BOX2:
    case ANARI_FLOAT32_BOX3:
    case ANARI_FLOAT32_BOX4:
    case ANARI_FLOAT64_BOX1:
    case ANARI_FLOAT64_BOX2:
    case ANARI_FLOAT64_BOX3:
    case ANARI_FLOAT64_BOX4:
    case ANARI_FLOAT32_MAT2:
    case ANARI_FLOAT32_MAT3:
    case ANARI_FLOAT32_MAT4:
    case ANARI_FLOAT32_QUAT_IJKW:
      return SK_FLOAT;
    default:
      return SK_INVALID;
    }
  }

  static ScalarKind checkedScalarKindOf(anari::DataType type)
  {
    ScalarKind kind = scalarKindOf(type);
    if (kind == SK_INVALID)
      throw std::runtime_error("#pynari: data type "+to_string(type)
                               +" is not (yet) supported for this operation");
    return kind;
  }
  
  static size_t scalarSizeOf(anari::DataType type)
  {
    size_t numComponents = anari::componentsOf(type);
    return numComponents ? anari::sizeOf(type)/numComponents : 0;
  }
  
  bool isObjectType(anari::DataType type)
  {
    switch (type) {
    case ANARI_OBJECT:
    case ANARI_ARRAY:
    case ANARI_ARRAY1D:
    case ANARI_ARRAY2D:
    case ANARI_ARRAY3D:
    case ANARI_CAMERA:
    case ANARI_FRAME:
    case ANARI_GEOMETRY:
    case ANARI_GROUP:
    case ANARI_INSTANCE:
    case ANARI_LIGHT:
    case ANARI_MATERIAL:
    case ANARI_RENDERER:
    case ANARI_SURFACE:
    case ANARI_SAMPLER:
    case ANARI_SPATIAL_FIELD:
    case ANARI_VOLUME:
    case ANARI_WORLD:
      return true;
    default:
      return false;
    }
  }

  anari::DataType objectTypeFromName(const std::string &objectType)
  {
    std::string n;
    for (char c : objectType)
      if (c != '_') n += (char)std::tolower(c);
    if (n.rfind("anari",0) == 0) n = n.substr(5);
    if (n == "camera")       return ANARI_CAMERA;
    if (n == "frame")        return ANARI_FRAME;
    if (n == "geometry")     return ANARI_GEOMETRY;
    if (n == "group")        return ANARI_GROUP;
    if (n == "instance")     return ANARI_INSTANCE;
    if (n == "light")        return ANARI_LIGHT;
    if (n == "material")     return ANARI_MATERIAL;
    if (n == "renderer")     return ANARI_RENDERER;
    if (n == "surface")      return ANARI_SURFACE;
    if (n == "sampler")      return ANARI_SAMPLER;
    if (n == "spatialfield") return ANARI_SPATIAL_FIELD;
    if (n == "volume")       return ANARI_VOLUME;
    if (n == "world")        return ANARI_WORLD;
    return ANARI_OBJECT;
  }
  
  /*! flatten a (possibly nested) python sequence or numpy array into
      a list of scalar python values */
  static void flattenInto(const py::handle &value,
                          std::vector<py::object> &out)
  {
    if (py::isinstance<py::str>(value))
      throw std::runtime_error("#pynari: expected a number or sequence "
                               "of numbers, but got a string");
    if (py::hasattr(value,"tolist") && !py::isinstance<py::list>(value)) {
      // numpy array or numpy scalar
      py::object asList = value.attr("tolist")();
      if (py::isinstance<py::list>(asList))
        return flattenInto(asList,out);
      out.push_back(asList);
      return;
    }
    if (py::isinstance<py::list>(value) || py::isinstance<py::tuple>(value)) {
      for (auto item : value)
        flattenInto(item,out);
      return;
    }
    out.push_back(py::reinterpret_borrow<py::object>(value));
  }

  static void writeScalar(uint8_t *dst, ScalarKind kind, size_t size,
                          const py::handle &_v)
  {
    py::object v = py::reinterpret_borrow<py::object>(_v);
    if (kind != SK_FLOAT && py::isinstance<py::float_>(v)) {
      // integer-typed parameter given as a float. this can happen
      // even if the app passed an int, because (since pybind11 3.x)
      // the float overloads of setParameter also match python ints;
      // accept such values as long as they're integral
      double d = v.cast<double>();
      if (d != std::floor(d))
        throw std::runtime_error("#pynari: cannot set non-integer value "
                                 +std::to_string(d)
                                 +" on an integer-typed parameter");
      v = py::int_(v); // exact, unlike a cast through long long
    }
    if (kind == SK_FLOAT) {
      double d = v.cast<double>();
      if (size == 4) { float f = (float)d; memcpy(dst,&f,4); }
      else if (size == 8) memcpy(dst,&d,8);
      else throw std::runtime_error("#pynari: unsupported float size");
    } else if (kind == SK_SINT) {
      int64_t i = v.cast<int64_t>();
      switch (size) {
      case 1: { int8_t  x = (int8_t)i;  memcpy(dst,&x,1); break; }
      case 2: { int16_t x = (int16_t)i; memcpy(dst,&x,2); break; }
      case 4: { int32_t x = (int32_t)i; memcpy(dst,&x,4); break; }
      case 8: memcpy(dst,&i,8); break;
      default: throw std::runtime_error("#pynari: unsupported int size");
      }
    } else {
      uint64_t u = v.cast<uint64_t>();
      switch (size) {
      case 1: { uint8_t  x = (uint8_t)u;  memcpy(dst,&x,1); break; }
      case 2: { uint16_t x = (uint16_t)u; memcpy(dst,&x,2); break; }
      case 4: { uint32_t x = (uint32_t)u; memcpy(dst,&x,4); break; }
      case 8: memcpy(dst,&u,8); break;
      default: throw std::runtime_error("#pynari: unsupported uint size");
      }
    }
  }

  static py::object readScalar(const uint8_t *src, ScalarKind kind,
                               size_t size)
  {
    if (kind == SK_FLOAT) {
      if (size == 4) { float f; memcpy(&f,src,4); return py::float_(f); }
      double d; memcpy(&d,src,8); return py::float_(d);
    } else if (kind == SK_SINT) {
      switch (size) {
      case 1: { int8_t  x; memcpy(&x,src,1); return py::int_(x); }
      case 2: { int16_t x; memcpy(&x,src,2); return py::int_(x); }
      case 4: { int32_t x; memcpy(&x,src,4); return py::int_(x); }
      default: { int64_t x; memcpy(&x,src,8); return py::int_(x); }
      }
    } else {
      switch (size) {
      case 1: { uint8_t  x; memcpy(&x,src,1); return py::int_(x); }
      case 2: { uint16_t x; memcpy(&x,src,2); return py::int_(x); }
      case 4: { uint32_t x; memcpy(&x,src,4); return py::int_(x); }
      default: { uint64_t x; memcpy(&x,src,8); return py::int_(x); }
      }
    }
  }
  
  std::vector<uint8_t> toAnariBytes(anari::DataType type,
                                    const py::handle &value)
  {
    ScalarKind kind = checkedScalarKindOf(type);
    size_t numComponents = anari::componentsOf(type);
    size_t scalarSize = scalarSizeOf(type);
    std::vector<py::object> scalars;
    flattenInto(value,scalars);
    if (scalars.size() != numComponents)
      throw std::runtime_error
        ("#pynari: a value of type "+to_string(type)+" needs "
         +std::to_string(numComponents)+" component(s), but "
         +std::to_string(scalars.size())+" were given");
    std::vector<uint8_t> bytes(anari::sizeOf(type));
    for (size_t i=0;i<numComponents;i++)
      writeScalar(bytes.data()+i*scalarSize,kind,scalarSize,scalars[i]);
    return bytes;
  }

  py::object fromAnariBytes(anari::DataType type, const void *mem)
  {
    ScalarKind kind = checkedScalarKindOf(type);
    size_t numComponents = anari::componentsOf(type);
    size_t scalarSize = scalarSizeOf(type);
    const uint8_t *src = (const uint8_t *)mem;
    if (type == ANARI_BOOL)
      return py::bool_(readScalar(src,kind,scalarSize).cast<int64_t>() != 0);
    if (numComponents == 1)
      return readScalar(src,kind,scalarSize);
    py::tuple t(numComponents);
    for (size_t i=0;i<numComponents;i++)
      t[i] = readScalar(src+i*scalarSize,kind,scalarSize);
    return t;
  }

  py::dtype numpyDTypeOf(anari::DataType type)
  {
    ScalarKind kind = checkedScalarKindOf(type);
    size_t size = scalarSizeOf(type);
    // note: py::dtype(std::string) would parse a PEP-3118 buffer
    // format, not a numpy type name, so use from_args() instead
    const char *name = nullptr;
    if (kind == SK_FLOAT)
      name = (size == 4) ? "float32" : "float64";
    else if (kind == SK_SINT)
      name = (size == 1) ? "int8" : (size == 2) ? "int16"
        : (size == 4) ? "int32" : "int64";
    else
      name = (size == 1) ? "uint8" : (size == 2) ? "uint16"
        : (size == 4) ? "uint32" : "uint64";
    return py::dtype::from_args(py::str(name));
  }

  py::array numpyViewOf(anari::DataType type, void *ptr,
                        const std::vector<uint64_t> &dims,
                        uint64_t elementStride)
  {
    if (isObjectType(type))
      throw std::runtime_error("#pynari: cannot create a numpy view of an "
                               "array of anari object handles");
    py::dtype dt = numpyDTypeOf(type);
    size_t numComponents = anari::componentsOf(type);
    if (elementStride == 0) elementStride = anari::sizeOf(type);
    std::vector<py::ssize_t> shape, strides;
    // numpy order is slowest dimension first
    for (int i=(int)dims.size()-1;i>=0;--i) {
      uint64_t stride = elementStride;
      for (int j=0;j<i;j++) stride *= dims[j];
      shape.push_back((py::ssize_t)dims[i]);
      strides.push_back((py::ssize_t)stride);
    }
    if (numComponents > 1) {
      shape.push_back((py::ssize_t)numComponents);
      strides.push_back((py::ssize_t)scalarSizeOf(type));
    }
    // non-owning base object, so numpy creates a view, not a copy
    py::capsule base(ptr,[](void *){});
    return py::array(dt,shape,strides,ptr,base);
  }

  py::buffer listToNumpy(const py::list &list)
  {
    py::object np = py::module_::import("numpy");
    return np.attr("asarray")(list).cast<py::buffer>();
  }

  bool isListOfObjects(const py::list &list)
  {
    for (auto item : list)
      if (!py::isinstance<Object>(item))
        return false;
    return true;
  }

  void setParameterGeneric(anari::Device device, anari::Object object,
                           const char *name, anari::DataType type,
                           const py::handle &value)
  {
    if (type == ANARI_STRING) {
      std::string s = value.cast<std::string>();
      anariSetParameter(device,object,name,ANARI_STRING,s.c_str());
      return;
    }
    if (isObjectType(type))
      throw std::runtime_error("#pynari: setParameter of object type "
                               +to_string(type)+" needs a pynari object");
    std::vector<uint8_t> bytes = toAnariBytes(type,value);
    anariSetParameter(device,object,name,type,bytes.data());
  }

  py::object queryProperty(anari::Device device, anari::Object object,
                           const std::string &name, anari::DataType type,
                           int waitMask)
  {
    if (type == ANARI_STRING) {
      const char *s = nullptr;
      if (!anariGetProperty(device,object,name.c_str(),ANARI_STRING,
                            &s,sizeof(s),(ANARIWaitMask)waitMask) || !s)
        return py::none();
      return py::str(s);
    }
    if (type == ANARI_STRING_LIST) {
      const char **l = nullptr;
      if (!anariGetProperty(device,object,name.c_str(),ANARI_STRING_LIST,
                            &l,sizeof(l),(ANARIWaitMask)waitMask) || !l)
        return py::none();
      py::list ret;
      while (*l) ret.append(py::str(*l++));
      return ret;
    }
    size_t size = anari::sizeOf(type);
    if (size == 0 || scalarKindOf(type) == SK_INVALID)
      throw std::runtime_error("#pynari: getProperty() does not support type "
                               +to_string(type));
    std::vector<uint8_t> mem(size);
    if (!anariGetProperty(device,object,name.c_str(),type,
                          mem.data(),size,(ANARIWaitMask)waitMask))
      return py::none();
    return fromAnariBytes(type,mem.data());
  }

  // ------------------------------------------------------------------
  // generic objects
  // ------------------------------------------------------------------
  
  GenericObject::GenericObject(Device::SP device,
                               const std::string &objectType,
                               const std::string &subtype)
    : Object(device),
      objectType(objectType),
      subtype(subtype),
      dataType(objectTypeFromName(objectType))
  {
    handle = anariNewObject(device->handle,objectType.c_str(),subtype.c_str());
    if (!handle)
      throw std::runtime_error("#pynari: device could not create object of type '"
                               +objectType+"', subtype '"+subtype+"'");
  }

  GenericObject::~GenericObject()
  {
    if (handle)
      fallbackDestructAndWarn(toString());
  }
  
  Object::Object(Device::SP device)
    : device(device)
  {
    device->listOfAllObjectsCreatedOnThisDevice.insert(this);
  }

  void Object::releaseInternalDataAndDeregisterOnDevice()
  {
    // let's first release the anari handle itself, while device is
    // still alive
    if (handle) {
      assert(device);
      anariRelease(device->handle,handle);
      handle = {};
    }

    // second, let's re-register ourselves on the device
    if (device)
      device->listOfAllObjectsCreatedOnThisDevice.erase(this);

    // finally, release our refcount on the device
    device = {};
    // from now on, we should be an empty hulk waiting for python
    // garbarge collection to delete us, but not storing any data nor
    // keeping any other objects alive.
  }


  /*! for objects that die while still having an active device
    handle (ie, it dies in python garbage collectio without haivng
    been formally release()'d by the app); this will print some
    debug info and force-release the specific object. In theory we
    could do this in ::~Object(), but this would require calling
    the virtual toString(), which at the point in time when parent
    descrutor gets called is no longer valid. */
  void Object::fallbackDestructAndWarn(const std::string &objectDescription)
  {
    assert(handle && "this warning should never get called for objects that"
           " have already been released!?");
    assert(device && "should never have a anari handle without a valid device");

    // iw - this can only happen if the app didn't properly release
    // either the object (which would have relased the handle),
    // _nor_ the device (which would have force-released all objects
    // when _it_ got released), so this is clearly the user not
    // following clean anari behavior.
    if (device->warnMissingReleases) {
      std::cout << "#pynari: python garbage'd a " << objectDescription << " object that hasn't been properly released." << std::endl;
    }
    releaseInternalDataAndDeregisterOnDevice();
  }

  Object::~Object()
  {
    assert(this && "deleted null object!?");
    if (handle)
      // this should always be called in the specific object's constructor, not here.
      fallbackDestructAndWarn("un-specified pynari object");
    else if (device)
      // object without a handle (eg, its constructor threw before
      // creating one) - still make sure the device doesn't keep a
      // dangling pointer to us
      device->listOfAllObjectsCreatedOnThisDevice.erase(this);
  }

  void Object::assertThisObjectIsValid()
  {
    assert(this->handle);
    assert(this->device);
  }
  
  void Object::commit()
  {
    assertThisObjectIsValid();
    anariCommitParameters(device->handle,this->handle);
  }

  void Object::releaseFromApp()
  {
    /* iw - the _app_ called pynari_object.release() (as it should
       have). This means we can (and should) release all internal data
       (->releaseInternalDataAndDeregisterOnDevice()), but keep in
       mind that this wrapper object itself may, thanks to python
       reference counting still be around for a while until python GC
       decides to actually delete it. This is ok - it's how python
       works - but make sure to NOT manually delete this (or any
       other) object; that's python's just, not ours. */

    if (appRefCount > 1) {
      // app had retain()'ed this object; only drop that reference
      --appRefCount;
      return;
    }
    appRefCount = 0;
    // let's lose all internal data and reference counts:
    releaseInternalDataAndDeregisterOnDevice();
  }

  static void throwIfReleased(const Object *obj, const char *what)
  {
    if (!obj->handle || !obj->device)
      throw std::runtime_error(std::string("#pynari: ")+what
                               +"() called on an object that has "
                               "already been released");
  }
  
  void Object::retain()
  {
    throwIfReleased(this,"retain");
    ++appRefCount;
  }
  
  void Object::unsetParameter(const char *name)
  {
    throwIfReleased(this,"unsetParameter");
    anariUnsetParameter(device->handle,handle,name);
  }
  
  void Object::unsetAllParameters()
  {
    throwIfReleased(this,"unsetAllParameters");
    anariUnsetAllParameters(device->handle,handle);
  }

  py::object Object::getProperty(const std::string &name, int type,
                                 int waitMask)
  {
    throwIfReleased(this,"getProperty");
    return queryProperty(device->handle,handle,name,
                         (anari::DataType)type,waitMask);
  }

  py::array Object::mapParameterArray(const std::string &name, int type,
                                      const std::vector<uint64_t> &dims)
  {
    throwIfReleased(this,"mapParameterArray");
    if (isObjectType((anari::DataType)type))
      throw std::runtime_error("#pynari: mapParameterArray() does not support "
                               "arrays of objects; use setParameterArray1D() "
                               "with a list of objects instead");
    uint64_t elementStride = 0;
    void *ptr = nullptr;
    switch (dims.size()) {
    case 1:
      ptr = anariMapParameterArray1D(device->handle,handle,name.c_str(),type,
                                     dims[0],&elementStride);
      break;
    case 2:
      ptr = anariMapParameterArray2D(device->handle,handle,name.c_str(),type,
                                     dims[0],dims[1],&elementStride);
      break;
    case 3:
      ptr = anariMapParameterArray3D(device->handle,handle,name.c_str(),type,
                                     dims[0],dims[1],dims[2],&elementStride);
      break;
    default:
      throw std::runtime_error("#pynari: mapParameterArray() needs 1, 2, or 3 "
                               "dimensions");
    }
    if (!ptr)
      throw std::runtime_error("#pynari: device could not map parameter array '"
                               +name+"'");
    return numpyViewOf((anari::DataType)type,ptr,dims,elementStride);
  }
  
  void Object::unmapParameterArray(const std::string &name)
  {
    throwIfReleased(this,"unmapParameterArray");
    anariUnmapParameterArray(device->handle,handle,name.c_str());
  }

  void Object::set_generic(const char *name, int type,
                           const py::object &value)
  {
    throwIfReleased(this,"setParameter");
    if (isObjectType((anari::DataType)type)) {
      if (value.is_none())
        return set_object(name,type,Object::SP());
      return set_object(name,type,value.cast<Object::SP>());
    }
    setParameterGeneric(device->handle,handle,name,
                        (anari::DataType)type,value);
  }

  void Object::setArray_list(const char *name,
                             int type, 
                             const py::list &list)
  {
    static bool warned = false;
    if (warned == false) {
      std::cout
        << "#pynari: this python app using pynari just called Object::setParameterArray()\n"
        << "#pynari: due to some changes in the ANARI SDK these calls are now (starting\n"
        << "#pynari: with v0.15) any such call should now be replaced with either\n"
        << "#pynari: setParameterArray1D, setParameterArray2D, or setParameterArray3D,\n"
        << "#pynari: depending on what dimensionality the underlying array is\n"
        << "#pynari: supposed to be. I'm trying my best to figure this out, but\n"
        << "#pynari: the better way would be for the app to swtich to the new\n"
        << "#pynari: intended behavior.\n"
        ;
      warned = true;
    }
    setArray1D_list(name,type,list);
  }
  
  void Object::setArray1D_list(const char *name,
                               int type, 
                               const py::list &list)
  {
    assertThisObjectIsValid();
    if (!isListOfObjects(list))
      return setArray1D_np(name,type,listToNumpy(list));
    std::vector<ANARIObject> objects;
    for (auto item : list) {
      Object::SP object = item.cast<Object::SP>();
      assert(object);
      ANARIObject handle = object->handle;
      objects.push_back(handle);
    }
    anari::Array1D array
      = anari::newArray1D(device->handle,
                          type,//ANARI_OBJECT,
                          objects.size());
      
    ANARIObject *mapped
      = (ANARIObject*)anariMapArray(device->handle,array);
    std::copy(objects.begin(),objects.end(),mapped);
    anariUnmapArray(device->handle,array);
    anari::setParameter(device->handle,this->handle,name,(ANARIArray1D)array);
    anariRelease(device->handle,array);
  }
  
  void Object::setArray_np(const char *name,
                             int type, 
                             const py::buffer &buffer)
  {
    static bool warned = false;
    if (warned == false) {
      std::cout
        << "#pynari: this python app using pynari just called Object::setParameterArray()\n"
        << "#pynari: due to some changes in the ANARI SDK these calls are now (starting\n"
        << "#pynari: with v0.15) any such call should now be replaced with either\n"
        << "#pynari: setParameterArray1D, setParameterArray2D, or setParameterArray3D,\n"
        << "#pynari: depending on what dimensionality the underlying array is\n"
        << "#pynari: supposed to be. I'm trying my best to figure this out, but\n"
        << "#pynari: the better way would be for the app to swtich to the new\n"
        << "#pynari: intended behavior.\n"
        ;
      warned = true;
    }
    std::shared_ptr<pynari::Array> array
      = device->newArray(type,buffer);
    switch (array->nDims) {
    case 1:
      anari::setParameter(device->handle,this->handle,name,
                          (ANARIArray1D)array->handle);
      break;
    case 2:
      anari::setParameter(device->handle,this->handle,name,
                          (ANARIArray2D)array->handle);
      break;
    case 3:
      anari::setParameter(device->handle,this->handle,name,
                          (ANARIArray3D)array->handle);
      break;
    default:
      throw std::runtime_error("invalid array type in Object::setArray_np()");
    }
    array->releaseFromApp();
  }

  void Object::setArray1D_np(const char *name,
                             int type, 
                             const py::buffer &buffer)
  {
    std::shared_ptr<pynari::Array> array
      = device->newArray1D(type,buffer);
    anari::setParameter(device->handle,this->handle,name,
                        (ANARIArray1D)array->handle);
    array->releaseFromApp();
  }

  
  void Object::setArray2D_np(const char *name,
                             int type, 
                             const py::buffer &buffer)
  {
    std::shared_ptr<pynari::Array> array
      = device->newArray2D(type,buffer);
    anari::setParameter(device->handle,this->handle,name,
                        (ANARIArray2D)array->handle);
    array->releaseFromApp();
  }
  
  void Object::setArray2D_list(const char *name, int type, 
                               const py::list &list)
  {
    if (isListOfObjects(list))
      throw std::runtime_error("#pynari: arrays of objects can only be 1D");
    setArray2D_np(name,type,listToNumpy(list));
  }
  
  void Object::setArray3D_list(const char *name, int type, 
                               const py::list &list)
  {
    if (isListOfObjects(list))
      throw std::runtime_error("#pynari: arrays of objects can only be 1D");
    setArray3D_np(name,type,listToNumpy(list));
  }
  
  void Object::setArray3D_np(const char *name,
                             int type, 
                             const py::buffer &buffer)
  {
    std::shared_ptr<pynari::Array> array
      = device->newArray3D(type,buffer);
    anari::setParameter(device->handle,this->handle,name,
                        (ANARIArray3D)array->handle);
    array->releaseFromApp();
  }

  void Object::set_and_release_object_notype(const char *name,
                                             const Object::SP &object)
  {
    set_object_notype(name,object);
    if (object)
      object->releaseFromApp();
  }
  
  void Object::set_object_notype(const char *name,
                                 const Object::SP &object)
  {
    if (!object)
      throw std::runtime_error
        ("#pynari: trying to set null object without specifying a type");
    set_object(name,object->anariType(),object);
  }
  
  void Object::set_and_release_object(const char *name,
                                      int type,
                                      const Object::SP &object)
  {
    set_object(name,type,object);
    if (object)
      object->releaseFromApp();
  }
  
  void Object::set_object(const char *name, int type, const Object::SP &object)
  {
    assertThisObjectIsValid();
    /* TODO: do some checking if 'type' matches anariType() */
    if (object) {
      if (type != object->anariType())
        std::cerr << "#pynari: warning - set(...type,object) called with an object "
                  << "that has different type than the provided type (object itself is "
                  << to_string(object->anariType())
                  << ", but setParam wants to set it as a "
                  << to_string(type) << ")"
                  << std::endl;

      anari::setParameter(device->handle,this->handle,
                          name,
                          type == ANARI_OBJECT
                          ? (int)object->anariType()
                          : (int)type,
                          (void*)&object->handle);
    } else
      anari::setParameter(device->handle,this->handle,
                          name,
                          type,//ANARI_OBJECT,
                          nullptr);
  }
    
  void Object::set_float(const char *name,
                         int type,
                         float v)
  {
    assertThisObjectIsValid();
    switch(type) {
    case ANARI_FLOAT32:
      return anari::setParameter(device->handle,handle,name,(float)v);
    default:
      return set_generic(name,type,py::cast(v));
    }
  }
    
  void Object::set_float2(const char *name,
                          int type,
                          const std::tuple<float,float> &_v)
  {
    assertThisObjectIsValid();
    
    // careful (issue #23): a tuple is not guaranteed to be in
    // standard layout (linear order of elements). use std::get
    // accessors to 'reformat' accordingly.
    float v[2] = {
      std::get<0>(_v),
      std::get<1>(_v)
    };
    switch(type) {
    case ANARI_FLOAT32_VEC2:
      return anari::setParameter(device->handle,handle,name,
                                 math::float2(v[0],v[1]));
    case ANARI_FLOAT32_BOX1: 
      return anariSetParameter(device->handle,handle,name,type,v);
      
    default:
      return set_generic(name,type,py::cast(_v));
    }
  }
    
  void Object::set_float3(const char *name,
                          int type, 
                          const std::tuple<float,float,float> &v)
  {
    assertThisObjectIsValid();
    switch(type) {
    case ANARI_FLOAT32_VEC3:
      return anari::setParameter(device->handle,this->handle,name,
                                 math::float3(std::get<0>(v),
                                              std::get<1>(v),
                                              std::get<2>(v)));
    default:
      return set_generic(name,type,py::cast(v));
    }
  }
    
  void Object::set_float4(const char *name,
                          int type, 
                          const std::tuple<float,float,float,float> &v)
  {
    assertThisObjectIsValid();
    switch(type) {
    case ANARI_FLOAT32_VEC4:
      return anari::setParameter(device->handle,this->handle,name,
                                 math::float4(std::get<0>(v),
                                              std::get<1>(v),
                                              std::get<2>(v),
                                              std::get<3>(v)));
    default:
      return set_generic(name,type,py::cast(v));
    }
  }
    
  void Object::set_float12(const char *name,
                           int type, 
                           const std::tuple<
                           float,float,float,float,
                           float,float,float,float,
                           float,float,float,float> &v)
  {
    assertThisObjectIsValid();
    switch(type) {
    case ANARI_FLOAT32_MAT3x4: {
      anari::math::mat4 mat = anari::math::identity;
      mat[0].x = std::get<0>(v);
      mat[0].y = std::get<1>(v);
      mat[0].z = std::get<2>(v);
      mat[1].x = std::get<3>(v);
      mat[1].y = std::get<4>(v);
      mat[1].z = std::get<5>(v);
      mat[2].x = std::get<6>(v);
      mat[2].y = std::get<7>(v);
      mat[2].z = std::get<8>(v);
      mat[3].x = std::get<9>(v);
      mat[3].y = std::get<10>(v);
      mat[3].z = std::get<11>(v);
      return anari::setParameter(device->handle,this->handle,name,mat);
    }
    default:
      return set_generic(name,type,py::cast(v));
    }
  }

  void Object::set_float16(const char *name,
                           int type, 
                           const std::tuple<
                           float,float,float,float,
                           float,float,float,float,
                           float,float,float,float,
                           float,float,float,float> &v)
  {
    assertThisObjectIsValid();
    switch(type) {
    case ANARI_FLOAT32_MAT4: {
      anari::math::mat4 mat = anari::math::identity;
      mat[0].x = std::get<0>(v);
      mat[0].y = std::get<1>(v);
      mat[0].z = std::get<2>(v);
      mat[0].w = std::get<3>(v);
      mat[1].x = std::get<4>(v);
      mat[1].y = std::get<5>(v);
      mat[1].z = std::get<6>(v);
      mat[1].w = std::get<7>(v);
      mat[2].x = std::get<8>(v);
      mat[2].y = std::get<9>(v);
      mat[2].z = std::get<10>(v);
      mat[2].w = std::get<11>(v);
      mat[3].x = std::get<12>(v);
      mat[3].y = std::get<13>(v);
      mat[3].z = std::get<14>(v);
      mat[3].w = std::get<15>(v);
      return anari::setParameter(device->handle,this->handle,name,mat);
    }
    default:
      return set_generic(name,type,py::cast(v));
    }
  }
  
  void Object::set_uint_vec(const char *name,
                            int type, 
                            const std::vector<uint> &v)
  {
    assertThisObjectIsValid();
    switch(type) {
    case ANARI_UINT32_VEC3:
      return anari::setParameter(device->handle,this->handle,name,
                                 math::uint3(v[0],v[1],v[2]));
    default:
      return set_generic(name,type,py::cast(v));
    }
  }

  void Object::set_float_vec(const char *name,
                             int type, 
                             const std::vector<float> &v)
  {
    assertThisObjectIsValid();
    switch(type) {
    case ANARI_FLOAT32_VEC3:
      return anari::setParameter(device->handle,this->handle,name,
                                 math::float3(v[0],v[1],v[2]));
    case ANARI_FLOAT32_MAT3x4: {
      anari::math::mat4 mat = anari::math::identity;
      if (v.size() != 12)
        throw std::runtime_error("setParameter(...,...MAT4X3,...) must only be used with tuple or list with 12 elements");
      const float *in = v.data();
      float *out = (float *)&mat;
      for (int y=0;y<4;y++)
        for (int x=0;x<3;x++)
          out[4*y+x] = in[3*y+x];
      return anari::setParameter(device->handle,this->handle,name,mat);
    }
    case ANARI_FLOAT32_MAT4: {
      anari::math::mat4 mat = anari::math::identity;
      if (v.size() != 16)
        throw std::runtime_error("setParameter(...,...MAT4X4,...) must only be used with tuple or list with 16 elements");
      std::copy(v.begin(),v.end(),(float*)&mat);
      return anari::setParameter(device->handle,this->handle,name,mat);
    }
    default:
      return set_generic(name,type,py::cast(v));
    }
  }

  void Object::set_string(const char *name, int type,
                          const std::string &stringValue)
  {
    assert(type == ANARI_STRING);
    anari::setParameter(device->handle,this->handle,name,stringValue.c_str());
  }

  void Object::set_string_notype(const char *name, 
                          const std::string &stringValue)
  {
    anari::setParameter(device->handle,this->handle,name,stringValue.c_str());
  }

  void Object::set_uint(const char *name,
                        int type,
                        uint v)
  {
    assertThisObjectIsValid();
    switch(type) {
    case ANARI_DATA_TYPE:
      return anari::setParameter(device->handle,this->handle,name,
                                 (anari::DataType)v);
    case ANARI_INT32:
      return anari::setParameter(device->handle,this->handle,name,
                                 (int)v);
    case ANARI_UINT32:
      return anari::setParameter(device->handle,this->handle,name,
                                 (uint)v);
    case ANARI_FLOAT32:
      return anari::setParameter(device->handle,this->handle,name,
                                 (float)v);
    default:
      return set_generic(name,type,py::cast(v));
    }
  }

  void Object::set_ulong(const char *name,
                         int type,
                         uint64_t v)
  {
    assertThisObjectIsValid();
    switch(type) {
    case ANARI_DATA_TYPE:
      return anari::setParameter(device->handle,this->handle,name,
                                 (anari::DataType)v);
    case ANARI_INT32:
      return anari::setParameter(device->handle,this->handle,name,
                                 (int)v);
    case ANARI_INT64:
      return anari::setParameter(device->handle,this->handle,name,
                                 (int64_t)v);
    case ANARI_UINT64:
      return anari::setParameter(device->handle,this->handle,name,
                                 (uint64_t)v);
    case ANARI_UINT32:
      return anari::setParameter(device->handle,this->handle,name,
                                 (uint)v);
    case ANARI_FLOAT32:
      return anari::setParameter(device->handle,this->handle,name,
                                 (float)v);
    default:
      return set_generic(name,type,py::cast(v));
    }
  }
  
  void Object::set_uint2(const char *name,
                         int type, 
                         const std::tuple<uint,uint> &v)
  {
    assertThisObjectIsValid();
    switch(type) {
    case ANARI_UINT32_VEC2:
      return anari::setParameter(device->handle,this->handle,name,
                                 math::uint2(std::get<0>(v),
                                             std::get<1>(v)));
    default:
      return set_generic(name,type,py::cast(v));
    }
  }
    
  void Object::set_uint3(const char *name,
                         int type, 
                         const std::tuple<uint,uint,uint> &v)
  { 
    assertThisObjectIsValid();
    switch(type) {
    case ANARI_FLOAT32_VEC3:
      return anari::setParameter(device->handle,this->handle,name,
                                 math::float3((float)std::get<0>(v),
                                              (float)std::get<1>(v),
                                              (float)std::get<2>(v)));
    case ANARI_UINT32_VEC3:
      return anari::setParameter(device->handle,this->handle,name,
                                 math::uint3((uint32_t)std::get<0>(v),
                                             (uint32_t)std::get<1>(v),
                                             (uint32_t)std::get<2>(v)));
    default:
      return set_generic(name,type,py::cast(v));
    }
  }
    
  void Object::set_uint4(const char *name,
                         int type, 
                         const std::tuple<uint,uint,uint,uint> &v)
  {
    assertThisObjectIsValid();
    switch(type) {
    case ANARI_UINT32_VEC4:
      return anari::setParameter(device->handle,this->handle,name,
                                 math::uint4((uint32_t)std::get<0>(v),
                                             (uint32_t)std::get<1>(v),
                                             (uint32_t)std::get<2>(v),
                                             (uint32_t)std::get<3>(v)));
    case ANARI_FLOAT32_VEC4:
      return anari::setParameter(device->handle,this->handle,name,
                                 math::float4((float)std::get<0>(v),
                                              (float)std::get<1>(v),
                                              (float)std::get<2>(v),
                                              (float)std::get<3>(v)));
    default:
      return set_generic(name,type,py::cast(v));
    }
  }
    
  
}

