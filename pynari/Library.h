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

#pragma once

#include "pynari/common.h"
#include <memory>
#include <string>
#include <vector>

namespace pynari {

  struct Context;

  /*! wrapper for an ANARILibrary, from which devices can be created.
      Every device keeps a reference to the library it came from */
  struct Library : public std::enable_shared_from_this<Library> {
    typedef std::shared_ptr<Library> SP;

    /*! loads the given library. 'default' is the one that the
        ANARI_LIBRARY environment variable specifies, if set; else the
        embedded barney, if there is one; else the installed 'barney' */
    Library(const std::string &libName);

    /*! anariNewDevice(); or, if there are any initializers (a dict of
        name:(type,value)), anariNewInitializedDevice() */
    std::shared_ptr<Context> newDevice(const std::string &subtype,
                                       const py::dict &initializers);
    std::vector<std::string> getDeviceSubtypes();
    std::vector<std::string> getDeviceExtensions(const std::string &subtype);
    void loadModule(const std::string &moduleName);
    void unloadModule(const std::string &moduleName);

    /*! called by the app, to say it won't use this library any more.
        Devices created from it remain valid. The actual library always
        stays loaded, see loadLibrary() in Library.cpp */
    void release();

    const std::string name;
    /*! whether this is the statically linked barney, which does not
        have an actual anari library (so 'handle' is null) */
    const bool embedded;

  private:
    anari::Device createDevice(const std::string &subtype,
                               const py::dict &initializers);
    void throwIfReleased() const;
    void throwIfNoModules() const;

    anari::Library handle = 0;
    bool released = false;
  };

  std::shared_ptr<Library> newLibrary(const std::string &libName);

  /*! shortcut for newLibrary(libName).newDevice(subtype,initializers) */
  std::shared_ptr<Context> newDevice(const std::string &libName,
                                     const std::string &subtype,
                                     const py::dict &initializers);
  /*! anariGetDeviceSubtypes() for the given library */
  std::vector<std::string> getDeviceSubtypes(const std::string &libName);
  /*! anariGetDeviceExtensions() for given library and device subtype */
  std::vector<std::string> getDeviceExtensions(const std::string &libName,
                                               const std::string &subtype);
}
