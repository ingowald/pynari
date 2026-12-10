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

#include "pynari/Group.h"
#include "pynari/Context.h"
#include "pynari/Surface.h"
#include "pynari/Volume.h"

namespace pynari {

  Group::Group(Device::SP device, const py::list &list)
    : Object(device)
  {
    handle = anari::newObject<anari::Group>(device->handle);
    std::vector<anari::Object> surfaces;
    std::vector<anari::Object> volumes;
    for (auto item : list) {
      Object::SP object = item.cast<Object::SP>();
      if (!object)
        throw std::runtime_error("#pynari: newGroup() list contains None");

      if (auto surface = std::dynamic_pointer_cast<Surface>(object)) {
        surfaces.push_back(surface->handle);
        continue;
      }
      if (auto volume = std::dynamic_pointer_cast<Volume>(object)) {
        volumes.push_back(volume->handle);
        continue;
      }
      throw std::runtime_error("#pynari: newGroup() can only take surfaces "
                               "and volumes, but got a " +
                               object->toString() +
                               "; set other parameters (eg, 'light') "
                               "via setParameterArray1D() instead");
    }

    if (!surfaces.empty())
      anari::setParameterArray1D(device->handle, handle, "surface",
                                 surfaces.data(), surfaces.size());
    if (!volumes.empty())
      anari::setParameterArray1D(device->handle, handle, "volume",
                                 volumes.data(), volumes.size());
    anari::commitParameters(device->handle, handle);
  }

  Group::~Group()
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
