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

#include "pynari/Frame.h"
#if PYNARI_HAVE_CUDA
#include <cuda_runtime.h>
#endif

namespace pynari {

  Frame::Frame(Device::SP device)
    : Object(device)
  {
    handle = anari::newObject<anari::Frame>(device->handle);
    anari::setParameter(device->handle, handle, "channel.color",
                        (anari::DataType)ANARI_UFIXED8_RGBA_SRGB);
  }

  Frame::~Frame()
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

  std::string Frame::toString() const
  {
    return "pynari::Frame";
  }

  void Frame::render(bool wait)
  {
    if (!handle || !device)
      throw std::runtime_error("#pynari: render() on released frame");
    anariRenderFrame(device->handle, (ANARIFrame)handle);
    renderedSinceCommit = true;
    if (wait)
      anariFrameReady(device->handle, (ANARIFrame)handle, ANARI_WAIT);
  }

  bool Frame::ready(int waitMask)
  {
    if (!handle || !device)
      throw std::runtime_error("#pynari: ready() on released frame");
    return anariFrameReady(device->handle, (ANARIFrame)handle,
                           (ANARIWaitMask)waitMask);
  }

  void Frame::discard()
  {
    if (!handle || !device)
      throw std::runtime_error("#pynari: discard() on released frame");
    anariDiscardFrame(device->handle, (ANARIFrame)handle);
  }

  uint64_t Frame::map(const std::string &channel)
  {
    ANARIDataType pixelType;
    uint32_t width, height;
    const void *ptr =
        anariMapFrame(device->handle, (ANARIFrame)handle, channel.c_str(),
                      &width, &height, &pixelType);
    return (uint64_t)ptr;
  }

  void Frame::unmap(const std::string &channel)
  {
    anariUnmapFrame(device->handle, (ANARIFrame)handle, channel.c_str());
  }

  void Frame::readGPU(uint64_t devicePtr, const std::string &channel)
  {
#if PYNARI_HAVE_CUDA
    size_t numBytes = 0;
    void *destPtr = (void *)devicePtr;
    uint32_t width, height;
    ANARIDataType pixelType;
    const void *srcPtr =
        anariMapFrame(device->handle, (ANARIFrame)this->handle, channel.c_str(),
                      &width, &height, &pixelType);

    if (pixelType == ANARI_UFIXED8_VEC4 || pixelType == ANARI_UFIXED8_RGBA_SRGB)
      numBytes = width * height * sizeof(uint32_t);
    else
      throw std::runtime_error(
          "pynari::FRame::readGPU currently only supporting frame buffers "
          "of format "
          "'ANARI_UFIXED8_VEC4', or "
          "'ANARI_UFIXED8_RGBA_SRGB'");

    cudaMemcpy(destPtr, srcPtr, numBytes, cudaMemcpyDefault);
    anariUnmapFrame(device->handle, (ANARIFrame)handle, channel.c_str());
#else
    throw std::runtime_error(
        "pnari::Frame::readGPU() requires building with CUDA support");
#endif
  }

  void Frame::commit()
  {
    Object::commit();
    committedChannelTypes = channelTypes;
    renderedSinceCommit = false;
  }

  void Frame::set_generic(const char *name, int type, const py::object &value)
  {
    Object::set_generic(name, type, value);
    if (type == ANARI_DATA_TYPE && std::string(name).rfind("channel.", 0) == 0)
      channelTypes[name] = (ANARIDataType)value.cast<int>();
  }

  void Frame::unsetParameter(const char *name)
  {
    Object::unsetParameter(name);
    channelTypes.erase(name);
  }

  void Frame::unsetAllParameters()
  {
    Object::unsetAllParameters();
    channelTypes.clear();
  }

  void Frame::checkChannelReadable(const std::string &channelName) const
  {
    static const std::map<std::string, ANARIDataType> requiredTypes = {
        {"channel.depth", ANARI_FLOAT32},
        {"channel.primitiveId", ANARI_UINT32},
        {"channel.objectId", ANARI_UINT32},
        {"channel.instanceId", ANARI_UINT32},
        {"channel.normal", ANARI_FLOAT32_VEC3},
        {"channel.motion", ANARI_FLOAT32_VEC2},
    };
    auto required = requiredTypes.find(channelName);
    if (required == requiredTypes.end())
      return;
    auto enabled = committedChannelTypes.find(channelName);
    if (enabled != committedChannelTypes.end() &&
        enabled->second == required->second) {
      if (!renderedSinceCommit)
        throw std::runtime_error(
            "cannot read frame channel '" + channelName + "': the frame has "
            "not been rendered since its last commitParameters()");
      return;
    }
    // anari::toString() returns, eg, "ANARI_FLOAT32"
    const std::string typeName =
        std::string(anari::toString(required->second)).substr(strlen("ANARI_"));
    throw std::runtime_error(
        "frame channel '" + channelName + "' is not enabled; call "
        "frame.setParameter('" + channelName + "', anari.DATA_TYPE, anari." +
        typeName + ") and frame.commitParameters() before rendering");
  }

  /*! copies mapped frame buffer data to a numpy array of shape
      (height,width), or (height,width,numChannels) if the pixels have
      more than one channel */
  template <typename T>
  static py::object copyToNumpy(const void *mapped,
                                uint32_t width, uint32_t height,
                                int numChannels)
  {
    std::vector<py::ssize_t> shape = {(py::ssize_t)height, (py::ssize_t)width};
    if (numChannels > 1)
      shape.push_back(numChannels);
    // no 'base' object passed, so this makes a copy
    return py::array_t<T>(shape, (const T *)mapped);
  }

  py::object Frame::get(const std::string &channelName)
  {
    if (!handle || !device)
      throw std::runtime_error("#pynari: get() on released frame");

    // channels like 'channel.colorCUDA' map to device memory, which we
    // can't copy from on the host
    const std::string cuda = "CUDA";
    if (channelName.size() >= cuda.size() &&
        channelName.compare(channelName.size() - cuda.size(), cuda.size(),
                            cuda) == 0)
      throw std::runtime_error("pynari::Frame::get() does not support device "
                               "memory channel '" + channelName +
                               "'; use map() or readGPU() instead");

    checkChannelReadable(channelName);

    uint32_t width = 0, height = 0;
    ANARIDataType pixelType = ANARI_UNKNOWN;
    const void *mapped =
        anariMapFrame(device->handle, (ANARIFrame)handle, channelName.c_str(),
                      &width, &height, &pixelType);
    if (!mapped) {
      anariUnmapFrame(device->handle, (ANARIFrame)handle, channelName.c_str());
      throw std::runtime_error(
          "could not map frame channel '" + channelName +
          "'; either the device does not support it, or no frame has been "
          "rendered yet");
    }

    py::object result;
    bool supported = true;
    switch (pixelType) {
    case ANARI_UFIXED8_VEC4:
    case ANARI_UFIXED8_RGBA_SRGB:
      result = copyToNumpy<uint8_t>(mapped, width, height, 4);
      break;
    case ANARI_FLOAT32:
      result = copyToNumpy<float>(mapped, width, height, 1);
      break;
    case ANARI_FLOAT32_VEC2:
      result = copyToNumpy<float>(mapped, width, height, 2);
      break;
    case ANARI_FLOAT32_VEC3:
      result = copyToNumpy<float>(mapped, width, height, 3);
      break;
    case ANARI_FLOAT32_VEC4:
      result = copyToNumpy<float>(mapped, width, height, 4);
      break;
    case ANARI_UINT32:
      result = copyToNumpy<uint32_t>(mapped, width, height, 1);
      break;
    default:
      supported = false;
    }
    anariUnmapFrame(device->handle, (ANARIFrame)handle, channelName.c_str());

    if (!supported)
      throw std::runtime_error("pynari::Frame::get(): channel '" + channelName +
                               "' has unsupported pixel type '" +
                               anari::toString(pixelType) + "'");
    return result;
  }

}
