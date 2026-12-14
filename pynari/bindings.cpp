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

#define PYBIND11_DETAILED_ERROR_MESSAGES 1
#include "pynari/Library.h"
#include "pynari/Context.h"
#include "pynari/World.h"
#include "pynari/Frame.h"
#include "pynari/Instance.h"
#include "pynari/Camera.h"
#include "pynari/Renderer.h"
#include "pynari/Surface.h"
#include "pynari/Material.h"
#include "pynari/Light.h"
#include "pynari/Sampler.h"
#include "pynari/Geometry.h"
#include "pynari/Group.h"
#include "pynari/Array.h"
#include "pynari/SpatialField.h"
#include "pynari/Volume.h"

PYBIND11_DECLARE_HOLDER_TYPE(T, std::shared_ptr<T>);

using namespace pynari;

namespace pynari {
  bool has_cuda_capable_gpu();
  /*! whether there is a GPU that pynari can render on: one that an
      embedded barney can use (CUDA, vulkan, or metal), or any CUDA one */
  bool has_gpu();
}

PYBIND11_MODULE(pynari, m)
{
  // optional module docstring
  m.doc() = "barney python wrappers";

  m.def("newLibrary", &pynari::newLibrary,
        "loads an anari library, from which devices can then be created "
        "with library.newDevice(). 'default' is the library specified by "
        "the ANARI_LIBRARY environment variable, if set; else the barney "
        "that is built into pynari, if there is one; else the installed "
        "'barney'. Any other name is the installed library of that name",
        py::arg("libName") = "default");
  // create one context; almost all functions are then per context
  m.def("newDevice", &pynari::newDevice,
        "creates a device of subtype 'devName' from the given library; "
        "same as newLibrary(libName).newDevice(devName,initializers)",
        py::arg("libName") = "default", py::arg("devName") = "default",
        py::arg("initializers") = py::dict());
  m.def("getDeviceSubtypes", &pynari::getDeviceSubtypes,
        "returns the list of device subtypes provided by the given "
        "anari library",
        py::arg("libName") = "default");
  m.def("getDeviceExtensions", &pynari::getDeviceExtensions,
        "returns the list of extensions supported by the given device "
        "subtype of the given anari library",
        py::arg("libName") = "default", py::arg("devName") = "default");

  m.attr("DATA_TYPE") = py::int_((int)ANARI_DATA_TYPE);
  m.attr("STRING") = py::int_((int)ANARI_STRING);
  m.attr("OBJECT") = py::int_((int)ANARI_OBJECT);
  m.attr("SURFACE") = py::int_((int)ANARI_SURFACE);
  m.attr("GEOMETRY") = py::int_((int)ANARI_GEOMETRY);
  m.attr("MATERIAL") = py::int_((int)ANARI_MATERIAL);
  m.attr("LIGHT") = py::int_((int)ANARI_LIGHT);
  m.attr("SAMPLER") = py::int_((int)ANARI_SAMPLER);
  m.attr("RENDERER") = py::int_((int)ANARI_RENDERER);
  m.attr("CAMERA") = py::int_((int)ANARI_CAMERA);
  m.attr("WORLD") = py::int_((int)ANARI_WORLD);
  m.attr("SPATIAL_FIELD") = py::int_((int)ANARI_SPATIAL_FIELD);
  m.attr("VOLUME") = py::int_((int)ANARI_VOLUME);
  m.attr("GROUP") = py::int_((int)ANARI_GROUP);
  m.attr("INSTANCE") = py::int_((int)ANARI_INSTANCE);

  m.attr("ARRAY") = py::int_((int)ANARI_ARRAY);
  m.attr("ARRAY1D") = py::int_((int)ANARI_ARRAY1D);
  m.attr("ARRAY2D") = py::int_((int)ANARI_ARRAY2D);
  m.attr("ARRAY3D") = py::int_((int)ANARI_ARRAY3D);

  m.attr("FLOAT32") = py::int_((int)ANARI_FLOAT32);
  m.attr("FLOAT32_VEC2") = py::int_((int)ANARI_FLOAT32_VEC2);
  m.attr("FLOAT32_VEC3") = py::int_((int)ANARI_FLOAT32_VEC3);
  m.attr("FLOAT32_VEC4") = py::int_((int)ANARI_FLOAT32_VEC4);

  m.attr("FLOAT32_MAT3x4") = py::int_((int)ANARI_FLOAT32_MAT3x4);
  m.attr("FLOAT32_MAT4X4") = py::int_((int)ANARI_FLOAT32_MAT4);
  m.attr("FLOAT32_MAT4") = py::int_((int)ANARI_FLOAT32_MAT4);

  m.attr("UINT32") = py::int_((int)ANARI_UINT32);
  m.attr("UINT32_VEC2") = py::int_((int)ANARI_UINT32_VEC2);
  m.attr("UINT32_VEC3") = py::int_((int)ANARI_UINT32_VEC3);
  m.attr("UINT32_VEC4") = py::int_((int)ANARI_UINT32_VEC4);

  m.attr("INT32") = py::int_((int)ANARI_INT32);
  m.attr("INT32_VEC2") = py::int_((int)ANARI_INT32_VEC2);
  m.attr("INT32_VEC3") = py::int_((int)ANARI_INT32_VEC3);
  m.attr("INT32_VEC4") = py::int_((int)ANARI_INT32_VEC4);

  m.attr("UINT64") = py::int_((int)ANARI_UINT64);
  m.attr("INT64") = py::int_((int)ANARI_INT64);

  m.attr("UFIXED8_VEC4") = py::int_((int)ANARI_UFIXED8_VEC4);
  m.attr("UFIXED8_RGBA_SRGB") = py::int_((int)ANARI_UFIXED8_RGBA_SRGB);

  // iw - not anari spelling, but ...
  m.attr("FLOAT") = py::int_((int)ANARI_FLOAT32);
  m.attr("float") = py::int_((int)ANARI_FLOAT32);
  m.attr("float2") = py::int_((int)ANARI_FLOAT32_VEC2);
  m.attr("float3") = py::int_((int)ANARI_FLOAT32_VEC3);
  m.attr("float4") = py::int_((int)ANARI_FLOAT32_VEC4);

  m.attr("UINT") = py::int_((int)ANARI_UINT32);
  m.attr("uint") = py::int_((int)ANARI_UINT32);
  m.attr("uint2") = py::int_((int)ANARI_UINT32_VEC2);
  m.attr("uint3") = py::int_((int)ANARI_UINT32_VEC3);
  m.attr("uint4") = py::int_((int)ANARI_UINT32_VEC4);

  m.attr("UINT8") = py::int_((int)ANARI_UINT8);
  m.attr("UINT8_VEC2") = py::int_((int)ANARI_UINT8_VEC2);
  m.attr("UINT8_VEC3") = py::int_((int)ANARI_UINT8_VEC3);
  m.attr("UINT8_VEC4") = py::int_((int)ANARI_UINT8_VEC4);

  m.attr("FLOAT32_BOX1") = py::int_((int)ANARI_FLOAT32_BOX1);
  m.attr("FLOAT32_BOX2") = py::int_((int)ANARI_FLOAT32_BOX2);
  m.attr("FLOAT32_BOX3") = py::int_((int)ANARI_FLOAT32_BOX3);
  m.attr("FLOAT32_BOX4") = py::int_((int)ANARI_FLOAT32_BOX4);
  m.attr("FLOAT32_RANGE1") = py::int_((int)ANARI_FLOAT32_BOX1);
  m.attr("FLOAT32_RANGE2") = py::int_((int)ANARI_FLOAT32_BOX2);
  m.attr("FLOAT32_RANGE3") = py::int_((int)ANARI_FLOAT32_BOX3);
  m.attr("FLOAT32_RANGE4") = py::int_((int)ANARI_FLOAT32_BOX4);

  // remaining anari data types, object types, and wait masks
  m.attr("DEVICE") = py::int_((int)ANARI_DEVICE);
  m.attr("FRAME") = py::int_((int)ANARI_FRAME);
  m.attr("BOOL") = py::int_((int)ANARI_BOOL);
  m.attr("VOID_POINTER") = py::int_((int)ANARI_VOID_POINTER);
  m.attr("STRING_LIST") = py::int_((int)ANARI_STRING_LIST);
  m.attr("DATA_TYPE_LIST") = py::int_((int)ANARI_DATA_TYPE_LIST);
  m.attr("PARAMETER_LIST") = py::int_((int)ANARI_PARAMETER_LIST);
  m.attr("INT8") = py::int_((int)ANARI_INT8);
  m.attr("INT8_VEC2") = py::int_((int)ANARI_INT8_VEC2);
  m.attr("INT8_VEC3") = py::int_((int)ANARI_INT8_VEC3);
  m.attr("INT8_VEC4") = py::int_((int)ANARI_INT8_VEC4);
  m.attr("UINT8") = py::int_((int)ANARI_UINT8);
  m.attr("UINT8_VEC2") = py::int_((int)ANARI_UINT8_VEC2);
  m.attr("UINT8_VEC3") = py::int_((int)ANARI_UINT8_VEC3);
  m.attr("UINT8_VEC4") = py::int_((int)ANARI_UINT8_VEC4);
  m.attr("INT16") = py::int_((int)ANARI_INT16);
  m.attr("INT16_VEC2") = py::int_((int)ANARI_INT16_VEC2);
  m.attr("INT16_VEC3") = py::int_((int)ANARI_INT16_VEC3);
  m.attr("INT16_VEC4") = py::int_((int)ANARI_INT16_VEC4);
  m.attr("UINT16") = py::int_((int)ANARI_UINT16);
  m.attr("UINT16_VEC2") = py::int_((int)ANARI_UINT16_VEC2);
  m.attr("UINT16_VEC3") = py::int_((int)ANARI_UINT16_VEC3);
  m.attr("UINT16_VEC4") = py::int_((int)ANARI_UINT16_VEC4);
  m.attr("INT32") = py::int_((int)ANARI_INT32);
  m.attr("INT32_VEC2") = py::int_((int)ANARI_INT32_VEC2);
  m.attr("INT32_VEC3") = py::int_((int)ANARI_INT32_VEC3);
  m.attr("INT32_VEC4") = py::int_((int)ANARI_INT32_VEC4);
  m.attr("UINT32") = py::int_((int)ANARI_UINT32);
  m.attr("UINT32_VEC2") = py::int_((int)ANARI_UINT32_VEC2);
  m.attr("UINT32_VEC3") = py::int_((int)ANARI_UINT32_VEC3);
  m.attr("UINT32_VEC4") = py::int_((int)ANARI_UINT32_VEC4);
  m.attr("INT64") = py::int_((int)ANARI_INT64);
  m.attr("INT64_VEC2") = py::int_((int)ANARI_INT64_VEC2);
  m.attr("INT64_VEC3") = py::int_((int)ANARI_INT64_VEC3);
  m.attr("INT64_VEC4") = py::int_((int)ANARI_INT64_VEC4);
  m.attr("UINT64") = py::int_((int)ANARI_UINT64);
  m.attr("UINT64_VEC2") = py::int_((int)ANARI_UINT64_VEC2);
  m.attr("UINT64_VEC3") = py::int_((int)ANARI_UINT64_VEC3);
  m.attr("UINT64_VEC4") = py::int_((int)ANARI_UINT64_VEC4);
  m.attr("FIXED8") = py::int_((int)ANARI_FIXED8);
  m.attr("FIXED8_VEC2") = py::int_((int)ANARI_FIXED8_VEC2);
  m.attr("FIXED8_VEC3") = py::int_((int)ANARI_FIXED8_VEC3);
  m.attr("FIXED8_VEC4") = py::int_((int)ANARI_FIXED8_VEC4);
  m.attr("UFIXED8") = py::int_((int)ANARI_UFIXED8);
  m.attr("UFIXED8_VEC2") = py::int_((int)ANARI_UFIXED8_VEC2);
  m.attr("UFIXED8_VEC3") = py::int_((int)ANARI_UFIXED8_VEC3);
  m.attr("UFIXED8_VEC4") = py::int_((int)ANARI_UFIXED8_VEC4);
  m.attr("FIXED16") = py::int_((int)ANARI_FIXED16);
  m.attr("FIXED16_VEC2") = py::int_((int)ANARI_FIXED16_VEC2);
  m.attr("FIXED16_VEC3") = py::int_((int)ANARI_FIXED16_VEC3);
  m.attr("FIXED16_VEC4") = py::int_((int)ANARI_FIXED16_VEC4);
  m.attr("UFIXED16") = py::int_((int)ANARI_UFIXED16);
  m.attr("UFIXED16_VEC2") = py::int_((int)ANARI_UFIXED16_VEC2);
  m.attr("UFIXED16_VEC3") = py::int_((int)ANARI_UFIXED16_VEC3);
  m.attr("UFIXED16_VEC4") = py::int_((int)ANARI_UFIXED16_VEC4);
  m.attr("FIXED32") = py::int_((int)ANARI_FIXED32);
  m.attr("FIXED32_VEC2") = py::int_((int)ANARI_FIXED32_VEC2);
  m.attr("FIXED32_VEC3") = py::int_((int)ANARI_FIXED32_VEC3);
  m.attr("FIXED32_VEC4") = py::int_((int)ANARI_FIXED32_VEC4);
  m.attr("UFIXED32") = py::int_((int)ANARI_UFIXED32);
  m.attr("UFIXED32_VEC2") = py::int_((int)ANARI_UFIXED32_VEC2);
  m.attr("UFIXED32_VEC3") = py::int_((int)ANARI_UFIXED32_VEC3);
  m.attr("UFIXED32_VEC4") = py::int_((int)ANARI_UFIXED32_VEC4);
  m.attr("FIXED64") = py::int_((int)ANARI_FIXED64);
  m.attr("FIXED64_VEC2") = py::int_((int)ANARI_FIXED64_VEC2);
  m.attr("FIXED64_VEC3") = py::int_((int)ANARI_FIXED64_VEC3);
  m.attr("FIXED64_VEC4") = py::int_((int)ANARI_FIXED64_VEC4);
  m.attr("UFIXED64") = py::int_((int)ANARI_UFIXED64);
  m.attr("UFIXED64_VEC2") = py::int_((int)ANARI_UFIXED64_VEC2);
  m.attr("UFIXED64_VEC3") = py::int_((int)ANARI_UFIXED64_VEC3);
  m.attr("UFIXED64_VEC4") = py::int_((int)ANARI_UFIXED64_VEC4);
  m.attr("FLOAT16") = py::int_((int)ANARI_FLOAT16);
  m.attr("FLOAT16_VEC2") = py::int_((int)ANARI_FLOAT16_VEC2);
  m.attr("FLOAT16_VEC3") = py::int_((int)ANARI_FLOAT16_VEC3);
  m.attr("FLOAT16_VEC4") = py::int_((int)ANARI_FLOAT16_VEC4);
  m.attr("FLOAT64") = py::int_((int)ANARI_FLOAT64);
  m.attr("FLOAT64_VEC2") = py::int_((int)ANARI_FLOAT64_VEC2);
  m.attr("FLOAT64_VEC3") = py::int_((int)ANARI_FLOAT64_VEC3);
  m.attr("FLOAT64_VEC4") = py::int_((int)ANARI_FLOAT64_VEC4);
  m.attr("UFIXED8_RGB_SRGB") = py::int_((int)ANARI_UFIXED8_RGB_SRGB);
  m.attr("UFIXED8_RA_SRGB") = py::int_((int)ANARI_UFIXED8_RA_SRGB);
  m.attr("UFIXED8_R_SRGB") = py::int_((int)ANARI_UFIXED8_R_SRGB);
  m.attr("INT32_BOX1") = py::int_((int)ANARI_INT32_BOX1);
  m.attr("INT32_BOX2") = py::int_((int)ANARI_INT32_BOX2);
  m.attr("INT32_BOX3") = py::int_((int)ANARI_INT32_BOX3);
  m.attr("INT32_BOX4") = py::int_((int)ANARI_INT32_BOX4);
  m.attr("FLOAT64_BOX1") = py::int_((int)ANARI_FLOAT64_BOX1);
  m.attr("FLOAT64_BOX2") = py::int_((int)ANARI_FLOAT64_BOX2);
  m.attr("FLOAT64_BOX3") = py::int_((int)ANARI_FLOAT64_BOX3);
  m.attr("FLOAT64_BOX4") = py::int_((int)ANARI_FLOAT64_BOX4);
  m.attr("UINT64_REGION1") = py::int_((int)ANARI_UINT64_REGION1);
  m.attr("UINT64_REGION2") = py::int_((int)ANARI_UINT64_REGION2);
  m.attr("UINT64_REGION3") = py::int_((int)ANARI_UINT64_REGION3);
  m.attr("UINT64_REGION4") = py::int_((int)ANARI_UINT64_REGION4);
  m.attr("FLOAT32_MAT2") = py::int_((int)ANARI_FLOAT32_MAT2);
  m.attr("FLOAT32_MAT3") = py::int_((int)ANARI_FLOAT32_MAT3);
  m.attr("FLOAT32_QUAT_IJKW") = py::int_((int)ANARI_FLOAT32_QUAT_IJKW);
  m.attr("NO_WAIT") = py::int_((int)ANARI_NO_WAIT);
  m.attr("WAIT") = py::int_((int)ANARI_WAIT);


  // -------------------------------------------------------
  auto object = py::class_<pynari::Object, std::shared_ptr<pynari::Object>>(
      m, "anari::Object");
  /*! set FROM a python pynari object */
  object.def("setParameter", &pynari::Object::set_object);
  object.def("setAndReleaseParameter", &pynari::Object::set_and_release_object);
  object.def("setParameter", &pynari::Object::set_object_notype);
  object.def("setAndReleaseParameter",
             &pynari::Object::set_and_release_object_notype);
  /*! set FROM a python string */
  object.def("setParameter", &pynari::Object::set_string);
  object.def("setParameter", &pynari::Object::set_string_notype);
  object.def("setParameterArray", &pynari::Object::setArray_list);
  object.def("setParameterArray1D", &pynari::Object::setArray1D_list);
  object.def("setParameterArray", &pynari::Object::setArray_np);
  object.def("setParameterArray1D", &pynari::Object::setArray1D_np);
  object.def("setParameterArray2D", &pynari::Object::setArray2D_np);
  object.def("setParameterArray3D", &pynari::Object::setArray3D_np);
  object.def("setParameterArray2D", &pynari::Object::setArray2D_list);
  object.def("setParameterArray3D", &pynari::Object::setArray3D_list);
  /*! set FROM any (non-object, non-string) python value - a
      scalar, tuple, list, or numpy array/scalar. note: there
      deliberately are no type-specific numeric overloads here:
      pybind11's overload resolution between int and float overloads
      is order-dependent (eg, numpy float32 values would get matched -
      and truncated - by integer overloads), so all numeric values go
      through one function that converts based on the given anari
      type */
  object.def("setParameter", &pynari::Object::set_generic);
  object.def("unsetParameter", &pynari::Object::unsetParameter,
             py::arg("name"));
  object.def("unsetAllParameters", &pynari::Object::unsetAllParameters);
  object.def("getProperty", &pynari::Object::getProperty,
             "queries a property of given name and type; returns None "
             "if the property is not available",
             py::arg("name"), py::arg("type"),
             py::arg("waitMask") = (int)ANARI_WAIT);
  object.def(
      "mapParameterArray1D",
      [](pynari::Object &self, const std::string &name, int type, uint64_t n1) {
        return self.mapParameterArray(name, type, {n1});
      },
      "maps a 1D parameter array; returns a numpy view into its "
      "memory. Must be followed by unmapParameterArray(name)",
      py::arg("name"), py::arg("type"), py::arg("numElements1"));
  object.def(
      "mapParameterArray2D",
      [](pynari::Object &self, const std::string &name, int type, uint64_t n1,
         uint64_t n2) { return self.mapParameterArray(name, type, {n1, n2}); },
      py::arg("name"), py::arg("type"), py::arg("numElements1"),
      py::arg("numElements2"));
  object.def(
      "mapParameterArray3D",
      [](pynari::Object &self, const std::string &name, int type, uint64_t n1,
         uint64_t n2, uint64_t n3) {
        return self.mapParameterArray(name, type, {n1, n2, n3});
      },
      py::arg("name"), py::arg("type"), py::arg("numElements1"),
      py::arg("numElements2"), py::arg("numElements3"));
  object.def("unmapParameterArray", &pynari::Object::unmapParameterArray,
             py::arg("name"));
  object.def("commitParameters", &pynari::Object::commit);
  object.def("retain", &pynari::Object::retain);
  object.def("release", &pynari::Object::releaseFromApp);
  // -------------------------------------------------------
  auto camera = py::class_<pynari::Camera, pynari::Object,
                           std::shared_ptr<pynari::Camera>>(m, "anari::Camera");
  // -------------------------------------------------------
  auto renderer =
      py::class_<pynari::Renderer, pynari::Object,
                 std::shared_ptr<pynari::Renderer>>(m, "anari::Renderer");
  // -------------------------------------------------------
  auto surface =
      py::class_<pynari::Surface, pynari::Object,
                 std::shared_ptr<pynari::Surface>>(m, "anari::Surface");
  // -------------------------------------------------------
  auto spatialField = py::class_<pynari::SpatialField, pynari::Object,
                                 std::shared_ptr<pynari::SpatialField>>(
      m, "anari::SpatialField");
  // -------------------------------------------------------
  auto volume = py::class_<pynari::Volume, pynari::Object,
                           std::shared_ptr<pynari::Volume>>(m, "anari::Volume");
  // -------------------------------------------------------
  auto material =
      py::class_<pynari::Material, pynari::Object,
                 std::shared_ptr<pynari::Material>>(m, "anari::Material");
  // -------------------------------------------------------
  auto light =
      py::class_<pynari::Light, pynari::Object, std::shared_ptr<pynari::Light>>(
          m, "anari::Light");
  // -------------------------------------------------------
  auto sampler =
      py::class_<pynari::Sampler, pynari::Object,
                 std::shared_ptr<pynari::Sampler>>(m, "anari::Sampler");
  // -------------------------------------------------------
  auto geometry =
      py::class_<pynari::Geometry, pynari::Object,
                 std::shared_ptr<pynari::Geometry>>(m, "anari::Geometry");
  // -------------------------------------------------------
  auto world =
      py::class_<pynari::World, pynari::Object, std::shared_ptr<pynari::World>>(
          m, "anari::World");

  world.def("getBounds", &pynari::World::getBounds);

  // -------------------------------------------------------
  auto group =
      py::class_<pynari::Group, pynari::Object, std::shared_ptr<pynari::Group>>(
          m, "anari::Group");
  // -------------------------------------------------------
  auto instance =
      py::class_<pynari::Instance, pynari::Object,
                 std::shared_ptr<pynari::Instance>>(m, "anari::Instance");
  // -------------------------------------------------------
  auto frame =
      py::class_<pynari::Frame, pynari::Object, std::shared_ptr<pynari::Frame>>(
          m, "anari::Frame");
  frame.def("render", &pynari::Frame::render,
            "renders the frame; with wait=False this only starts "
            "rendering, use ready() to check/wait for completion",
            py::arg("wait") = true);
  frame.def("ready", &pynari::Frame::ready,
            py::arg("waitMask") = (int)ANARI_NO_WAIT);
  frame.def("discard", &pynari::Frame::discard);
  frame.def("get", &pynari::Frame::get);
  frame.def("map", &pynari::Frame::map);
  frame.def("unmap", &pynari::Frame::unmap);
  frame.def("readGPU", &pynari::Frame::readGPU);

  // -------------------------------------------------------
  auto array =
      py::class_<pynari::Array, pynari::Object, std::shared_ptr<pynari::Array>>(
          m, "anari::Array");
  array.def("map", &pynari::Array::map,
            "maps the array and returns a numpy view into its memory; "
            "must be followed by unmap()");
  array.def("unmap", &pynari::Array::unmap);
  // -------------------------------------------------------
  auto genericObject = py::class_<pynari::GenericObject, pynari::Object,
                                  std::shared_ptr<pynari::GenericObject>>(
      m, "anari::GenericObject");
  // -------------------------------------------------------
  auto library = py::class_<pynari::Library, std::shared_ptr<pynari::Library>>(
      m, "anari::Library");
  library.def_readonly("name", &pynari::Library::name);
  library.def("newDevice", &pynari::Library::newDevice,
              "creates a device of the given subtype from this library. If "
              "'initializers' is given (as a dict of name:(type,value)), the "
              "device gets created with anariNewInitializedDevice()",
              py::arg("devName") = "default",
              py::arg("initializers") = py::dict());
  library.def("getDeviceSubtypes", &pynari::Library::getDeviceSubtypes,
              "returns the list of device subtypes this library provides");
  library.def("getDeviceExtensions", &pynari::Library::getDeviceExtensions,
              "returns the list of extensions that the given device subtype "
              "supports",
              py::arg("devName") = "default");
  library.def("loadModule", &pynari::Library::loadModule, py::arg("name"));
  library.def("unloadModule", &pynari::Library::unloadModule, py::arg("name"));
  library.def("release", &pynari::Library::release,
              "releases the library. Devices created from it remain valid");
  // // -------------------------------------------------------
  auto context =
      py::class_<pynari::Context, std::shared_ptr<Context>>(m, "anari::Device");
  context.def("setParameter", &pynari::Context::set_generic);
  context.def("unsetParameter", &pynari::Context::unsetParameter,
              py::arg("name"));
  context.def("unsetAllParameters", &pynari::Context::unsetAllParameters);
  context.def("getProperty", &pynari::Context::getProperty, py::arg("name"),
              py::arg("type"), py::arg("waitMask") = (int)ANARI_WAIT);
  context.def("loadModule", &pynari::Context::loadModule, py::arg("name"));
  context.def("unloadModule", &pynari::Context::unloadModule, py::arg("name"));
  context.def("commitParameters", &pynari::Context::commit);
  context.def("release", &pynari::Context::releaseFromApp);


  // // -------------------------------------------------------

  m.def("has_cuda_capable_gpu", &pynari::has_cuda_capable_gpu);
  m.def("has_gpu", &pynari::has_gpu);

  context.def("newCamera", &pynari::Context::newCamera);
  context.def("newGroup", &pynari::Context::newGroup,
              py::arg("list") = py::list());
  context.def("newObject", &pynari::Context::newObject,
              "generic anariNewObject(); objectType is eg 'geometry' or "
              "the name of an extension object type",
              py::arg("objectType"), py::arg("subtype"));
  context.def("newInstance", &pynari::Context::newInstance);
  context.def("newRenderer", &pynari::Context::newRenderer);
  context.def("newSurface", &pynari::Context::newSurface);
  context.def("newSpatialField", &pynari::Context::newSpatialField);
  context.def("newVolume", &pynari::Context::newVolume);
  context.def("newMaterial", &pynari::Context::newMaterial);
  context.def("newLight", &pynari::Context::newLight);
  context.def("newWorld", &pynari::Context::newWorld);
  context.def("newFrame", &pynari::Context::newFrame);
  context.def("newGeometry", &pynari::Context::newGeometry);
  context.def("newSampler", &pynari::Context::newSampler);

  context.def("newArray", &pynari::Context::newArray);
  context.def("newArray1D", &pynari::Context::newArray1D);
  context.def("newArray2D", &pynari::Context::newArray2D);
  context.def("newArray3D", &pynari::Context::newArray3D);
  context.def("newArray", &pynari::Context::newArray_objects);
  context.def("newArray1D", &pynari::Context::newArray1D_objects);
  context.def("newArray2D", &pynari::Context::newArray2D_list);
  context.def("newArray3D", &pynari::Context::newArray3D_list);

  context.def("getObjectSubtypes", &pynari::Context::getObjectSubtypes,
              "returns a list of strings that list all subtypes of the given "
              "ANARI type supported by this device",
              py::arg("type"));
  context.def("getObjectInfo", &pynari::Context::getObjectInfo,
              "returns a dictionary that describes the object. "
              "The entry 'description' is a string and gives a high-level "
              "description of the object; the 'parameters' field is "
              "a list of strings that lists which parameters that object "
              "understands (also see getParamterInfo)",
              py::arg("type"), py::arg("subtype") = "default");
  context.def("getParameterInfo", &pynari::Context::getParameterInfo,
              "returns a dictionary that describes a given object type's "
              "parameter of that given name.",
              py::arg("type"),
              py::arg("subtype") =
                  "subtype of object class whose param we are querying",
              py::arg("paramName") = "name of parameter being queried",
              py::arg("paramType") = "type of the parameter being queried");
}
