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

#include "pynari/Array.h"
#include <cstdlib>

namespace pynari {

  /*! creates an anari array of given type and dimensionality from a
      python buffer (eg, a numpy array); the buffer gets converted to
      the scalar type matching the anari type if required. Returns
      the anari handle, and writes the per-dimension element counts
      into 'dims' */
  anari::Array importArray(anari::Device device,
                           anari::DataType type,
                           const py::buffer &buffer,
                           int const nDims,
                           std::vector<uint64_t> &dims)
  {
    py::dtype dt = numpyDTypeOf(type);
    py::array arr = py::array::ensure(buffer);
    if (!arr)
      throw std::runtime_error("#pynari: could not convert buffer to array");
    arr = py::array(arr.attr("astype")(dt,py::arg("order")="C",
                                       py::arg("copy")=false));
    const uint64_t D = anari::componentsOf(type);
    const uint64_t numScalarsInArray = arr.size();
    const int ndim = (int)arr.ndim();
    auto shape = [&](int i) { return (uint64_t)arr.shape(i); };
    
    if (nDims == 1) {
      if (numScalarsInArray % D)
        throw std::runtime_error("#pynari: number of scalars in array is not "
                                 "a multiple of the number of components of "
                                 +to_string(type));
      dims = { numScalarsInArray/D };
    } else if (nDims == 2) {
      if (ndim == 2 && D == 1)
        dims = { shape(1), shape(0) };
      else if (ndim == 3 && shape(2) == D)
        dims = { shape(1), shape(0) };
      else
        throw std::runtime_error("cannot create array of this dim and shape!?");
    } else if (nDims == 3) {
      if (ndim == 3 && D == 1)
        dims = { shape(2), shape(1), shape(0) };
      else if (ndim == 4 && shape(3) == D)
        dims = { shape(2), shape(1), shape(0) };
      else
        throw std::runtime_error("cannot create array of this dim and shape!?");
    } else {
      throw std::runtime_error("invalid array dimensionality");
    }

    anari::Array handle = 0;
    if (nDims == 1)
      handle = anari::newArray1D(device,type,dims[0]);
    else if (nDims == 2)
      handle = anari::newArray2D(device,type,dims[0],dims[1]);
    else
      handle = anari::newArray3D(device,type,dims[0],dims[1],dims[2]);
    
    void *ptr = anariMapArray(device,handle);
    // note: do not use arr.itemsize() here - older pybind11 versions
    // read that from a numpy struct field that moved in numpy 2.x. We
    // converted to the matching scalar type above, so we know the size.
    const uint64_t scalarSize = anari::sizeOf(type)/D;
    ::memcpy(ptr,arr.data(),numScalarsInArray*scalarSize);
    anariUnmapArray(device,handle);
    return handle;
  }
  
  Array::Array(Device::SP device,
               int numDims,
               anari::DataType type,
               const py::buffer &buffer)
    : Object(device),
      nDims(numDims),
      elementType(type),
      numObjects(0)
  {
    this->handle = importArray(device->handle,type,buffer,nDims,dims);
    PYNARI_TRACK_LEAKS(std::cout << "@pynari: created DATA-array"
                       << std::endl);
  }
  
  Array::Array(Device::SP device,
               anari::DataType type,
               const std::vector<Object::SP> &objects)
    : Object(device),
      elementType(type),
      numObjects(objects.size())
  {
    nDims = 1;
    dims = { (uint64_t)objects.size() };
    anari::Array1D array
      = anari::newArray1D(device->handle,
                          type,
                          objects.size());
    this->handle = array;
    // do we need to release here?
    assertThisObjectIsValid();
    std::vector<ANARIObject> anariObjects;
    for (auto object : objects) {
      assert(object);
      ANARIObject handle = object->handle;
      anariObjects.push_back(handle);
    }
      
    ANARIObject *mapped
      = (ANARIObject*)anariMapArray(device->handle,array);
    std::copy(anariObjects.begin(),anariObjects.end(),mapped);
    anariUnmapArray(device->handle,array);
  }

  py::array Array::map()
  {
    if (!handle || !device)
      throw std::runtime_error("#pynari: map() called on released array");
    if (isObjectType(elementType))
      throw std::runtime_error("#pynari: arrays of objects cannot be mapped "
                               "to numpy");
    void *ptr = anariMapArray(device->handle,(anari::Array)handle);
    if (!ptr)
      throw std::runtime_error("#pynari: device could not map array");
    return numpyViewOf(elementType,ptr,dims);
  }

  void Array::unmap()
  {
    if (!handle || !device)
      throw std::runtime_error("#pynari: unmap() called on released array");
    anariUnmapArray(device->handle,(anari::Array)handle);
  }
  
  Array::~Array()
  {
    /* do NOT anariRelease() our handle here, for two reasons: First,
       this should have been released already in 'releaseFromApp()',
       when the app called pynari_object.release() (as it _should_
       have done). Second, even if the app 'forgot' to do that we want
       this to be detected and handled cleanly by device and parent
       object:: code, so let's not interfere with this here. */
    if (handle)
      // this should always be called in the specific object's constructor, not here.
      fallbackDestructAndWarn(toString());
  }
}
