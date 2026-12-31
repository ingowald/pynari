![Collage of Samples](https://raw.githubusercontent.com/ingowald/pynari/main/collage-pynari.jpg)

# `pyNARI` - a Python Interface for ANARI

PyNari is a thin python wrapper over the Khronos `ANARI` API
(https://registry.khronos.org/ANARI/) that allows for using ANARI
functionality directly from python programs.

Pynari has a 1:1 mapping between ANARI and pynari types and
functionality, with just minor changes to make the API more "pythonic"
(eg, functions that operate on actual objects are python *methods* on
those objects), as well as a bit more concise and readable.

There are two pip packages, `pynari` and `pynari-vulkan`. They are the
same except for the renderer that is built into them; see [Installing and
Running](#installing-and-running) for which one to use.

For a more complete example see, e.g.,
https://github.com/ingowald/pynari/blob/main/samples/sample01.py, but in
short, the syntax is about like this:

```python
import pynari as anari
import numpy as np

device = anari.newDevice('default')

camera = device.newCamera('perspective')
camera.setParameter('position',anari.FLOAT32_VEC3, [0.,0.,0.])
...
mesh = device.newGeometry('triangle')
vertex = np.array([
  -1.0, -1.0, 3.0,
  -1.0,  1.0, 3.0,
   1.0, -1.0, 3.0,
   0.1,  0.1, 0.3
], dtype = np.float32)
array = device.newArray1D(anari.FLOAT32_VEC3,vertex)
mesh.setParameter('vertex.position', anari.ARRAY1D, array)
...
frame = device.newFrame()
...
frame.render()
...
# returns a numpy array of shape (height,width,4); np.uint8 by default
color_buffer = frame.get('channel.color')
```


# PyNARI equivalents of ANARI Data Types

## Low-level types

ANARI has a lot of data types of the form `ANARI_FLOAT32`,
`ANARI_FLOAT32_VEC3`, `ANARI_ARRAY1D`, etc. In `pynari`, any such type
`ANARI_SOMETHING` is expressed as `anari.SOMETHING`; i.e.,
`ANARI_FLOAT32_VEC3` becomes `anari.FLOAT32_VEC3`. Additionally, for
typical scalar/vector types we also allow numpy or CUDA style naming,
i.e., instead of `anari.FLOAT32_VEC3` you can also use `anari.float3`.


## Scalar and Vector types

ANARI Vector types can be expressed as either python lists, or python
tuples, or numpy arrays. Eg, all of the following are valid:

- `matte.setParameter('color',anari.float3,(.5,.5,.5))`
- `matte.setParameter('color',anari.float3,[.5,.5,.5])`
- `matte.setParameter('color',anari.float3,np.array([.5,.5,.5],dtype=np.float32))`

## Array types

For all *numerical* array types (ie, arrays of scalars, or arrays of
vector types) we use numpy arrays of the underlying scalar types:

```python
vertex = np.array([
  -1.0, -1.0, 3.0,
  -1.0,  1.0, 3.0,
   1.0, -1.0, 3.0,
   0.1,  0.1, 0.3
], dtype = np.float32)
array = device.newArray1D(anari.FLOAT32_VEC3,vertex)
```

Note that arrays of vector types and arrays of scalar types will
automatically convert; e.g., in the example just given an array of 12
floats is implicitly the same as an array of 4 float3 vectors.

For all arrays of ANARI object types (e.g., an array of lights, an
array of surfaces, etc), simply use a python list:

```python
world.setParameterArray1D('surface', anari.SURFACE, [ surface ])
```

# PyNARI equivalents of ANARI API Functions

In ANARI, API functions are C99 style functions, but almost always
 called "on" either a specific ANARI device (e.g.,
 `anariNewRenderer(device,..)`, `anariNewLight(device,...)`, etc), or
 on a specific ANARI object that was previously created (e.g.,
 `anariCommitParameters(device,object)`,
 `anariSetParameter(device,object,...)`, etc.

 In pynari, we use a more pythonic/object-oriented way and instead map
 each such function to a method on either a device, or an
 object. I.e., functions that operate on a device become methods of
 that device:

 - `anariNewRenderer(device,..)` becomes `device.newRenderer(...)`
 - `anariNewLight(device,..)` becomes `device.newLight(...)`
 - ...

 Similarly, methods that operate on a given object become methods
 of that object:

- `anariCommitParameters(device,object,...)` becomes `object.commitParameters(...)`
- `anariSetParameter(device,object,...)` becomes `object.setParameter(...)`
- `anariRenderFrame(device,frame)` becomes `frame.render()`
- ...

# Biggest Differences to the ANARI C API

As described above, almost all functions in the ANARI C API have very
clear and direct equivalents in `pynari`, and only change in syntax.

There are, however, a few cases where we decided to slightly simplify
some of the more low-level concepts of the ANARI API.

## Libraries and Device Creation

In ANARI, creating a device takes two steps: first load a library, then
create a device (of a given subtype) from that. In pynari, this is

```python
library = anari.newLibrary('helide')   # anariLoadLibrary()
device = library.newDevice('default')  # anariNewDevice()
```

Both arguments default to `'default'`. A library also has
`getDeviceSubtypes()`, `getDeviceExtensions(subtype)`,
`loadModule(name)`, `unloadModule(name)`, and `release()`. Devices remain
valid if their library is released before them.

Most apps do not need the library itself, and can create a device from a
given library in a single step: `anari.newDevice(libName, subtype)` is a
shortcut for `anari.newLibrary(libName).newDevice(subtype)`. Both
arguments are optional here, too:

```python
device = anari.newDevice()                  # default device of default library
device = anari.newDevice('helide')          # default device of 'helide' library
device = anari.newDevice('default', 'mpi')  # 'mpi' device of default library
```

The library name can be

- `'default'`, which picks a library as follows:

  - if the `ANARI_LIBRARY` environment variable is set, the installed
    library of that name;

  - otherwise, if pynari was built with an embedded `barney` (as both pip
    packages are; see also `PYNARI_EMBED_BARNEY`, below), that one.
    `pynari` renders on the GPU if there is a suitable one (with OptiX on
    linux and windows, with Metal on Macs), else on the CPU;
    `pynari-vulkan` always requires a suitable GPU;

  - otherwise (as in most local builds), the installed `barney` library;

- any other name: the installed ANARI library of that name. This includes
  `'barney'`, which never is the embedded one.

### Data-Parallel Rendering: the `'mpi'` Device

For data-parallel rendering with MPI, where each rank has its own part of
the scene, use the `'mpi'` device of a library that has one, and tell it
which communicator to use:

```python
from mpi4py import MPI
device = anari.newDevice('default', 'mpi')
device.setParameter('pointer_to_mpi_communicator', anari.UINT64,
                    MPI._addressof(MPI.COMM_WORLD))
device.commitParameters()
```

Note that the subtype is the *second* argument; `anari.newDevice('mpi')`
would look for a library called `mpi`.

The `barney` that is embedded in the pip packages does not support MPI,
and only has a `'default'` device. With those, use a separately installed
`barney` that was built with MPI support: either by name, with
`anari.newDevice('barney', 'mpi')`; or by setting `ANARI_LIBRARY`:

```
mpirun -x ANARI_LIBRARY=barney -n 6 python3 samples/sample06.py -o sample06.jpg
```

See `samples/sample06.py` for a complete example.

## Querying what a Device supports

Which subtypes of a given object type a device supports depends on the
device. To find out, use `device.getObjectSubtypes(type)`, which is
`anariGetObjectSubtypes()`, and returns a list of strings:

```python
device.getObjectSubtypes(anari.GEOMETRY)
# e.g., ['cone', 'cylinder', 'curve', 'quad', 'sphere', 'triangle', 'isosurface']
```

If the device does not report any subtypes for that type, the list is empty.

For the parameters of a given subtype, see `device.getObjectInfo()` and
`device.getParameterInfo()`; `samples/sample-getInfo.py` shows how to use
all three.

## Rendering and Frame Buffer mapping

ANARI allows for asynchronous frame rendering, and thus requires to
both 'start' and 'wait for' frames to finish. In `pynari`, this gets
simplified to simply calling `frame.render()`, which renders a frame
and waits for completion.

Once a frame is rendered, ANARI allows for "mapping" the resulting
buffers, and processing them as plain C99 arrays/pointers. In pynari,
we instead return the frame buffer contents as numpy arrays. The type
and shape of the array depend on the format of the channel:

| Channel | Format | Array returned by `frame.get()` |
|---------|--------|---------------------------------|
| `'channel.color'` | `anari.UFIXED8_RGBA_SRGB` (the default), `anari.UFIXED8_VEC4` | `(height,width,4)`, `np.uint8` |
| `'channel.color'` | `anari.FLOAT32_VEC4` | `(height,width,4)`, `np.float32` |
| `'channel.depth'` | `anari.FLOAT32` | `(height,width)`, `np.float32` |
| `'channel.primitiveId'`, `'channel.objectId'`, `'channel.instanceId'` | `anari.UINT32` | `(height,width)`, `np.uint32` |
| `'channel.normal'` | `anari.FLOAT32_VEC3` | `(height,width,3)`, `np.float32` |

Only the color channel is enabled by default. Any other channel has to be
enabled on the frame *before* rendering, with the format listed above:

```
frame.setParameter('channel.depth', anari.DATA_TYPE, anari.FLOAT32)
frame.setParameter('channel.primitiveId', anari.DATA_TYPE, anari.UINT32)
frame.commitParameters()
frame.render()
depth = frame.get('channel.depth')
primID = frame.get('channel.primitiveId')
```

Which channels are available depends on the device; `get()` raises an
exception if a channel is not enabled, or if the device cannot map it.
Other than for the color channel, it also does so if the frame has not
been rendered since the last `frame.commitParameters()`.

The first row of these arrays is the *bottom* row of the image. Frame
buffers returned by `get()` do not get mapped and thus do not require
unmapping, either.

# Installing and Running

The easiest way to install pynari is through pip. There are two packages,
which only differ in the renderer that is built into them:

| Package | Built-in renderer (as of 1.7.0) | Runs on |
|---------|---------------------------------|---------|
| [`pynari`](https://pypi.org/project/pynari/) | linux and windows: [barney](https://github.com/NVIDIA/barney) 1.5.0, with its OptiX and CPU backends | NVIDIA GPUs; CPU if there is none |
| | Macs (new in 1.5.2): [barney-metal](https://github.com/ingowald/barney-metal), a port of barney 1.5.0 to Apple's Metal, plus the CPU backend | Macs with Apple Silicon, and macOS 15 or newer |
| `pynari-vulkan` (new in 1.5.1) | [barney-vkn](https://github.com/vulkanite/barney-vkn) 1.5.0, a community port of barney to Vulkan | GPUs of any vendor whose Vulkan driver supports hardware ray tracing; no CPU fallback |

On NVIDIA GPUs, on Macs, or without a GPU, use `pynari`:

```
pip install pynari
```

On other GPUs (linux and windows only), use `pynari-vulkan`:

```
pip install pynari-vulkan
```

Both get imported as `pynari`, so the same scripts work with either. They
also install the same files, so **only install one of the two**; to
switch, first run `pip uninstall pynari pynari-vulkan`. For requirements
and limitations of the Vulkan version, see
[README-vulkan.md](https://github.com/ingowald/pynari/blob/main/README-vulkan.md).

On Macs, the first rendering after installing pynari takes several seconds
longer, because macOS has to compile the ray tracing code for your GPU. The
Metal renderer does not denoise. Intel Macs, and versions of macOS before 15,
are not supported.

The built-in renderer is only the default: with either package, you can
use any other installed ANARI library through `anari.newDevice('libName')`
or the `ANARI_LIBRARY` environment variable.

To run the samples you will also need `matplotlib` and `pillow`:

```
pip install matplotlib pillow
python3 samples/sample01.py              # opens a window
python3 samples/sample01.py -o out.jpg   # saves to a file
```

# Building from Source

- To *build*: first download, build, and install the official ANARI
  SDK (https://github.com/KhronosGroup/ANARI-SDK). Once the SDK is
  installed this project should build out of the box with `cmake`. Once
  built, you should have a library of name
  `pynari.cpython-312-x86_64-linux-gnu.so` (or similar for other
  python versions and operating systems).

- To *embed* the `barney` device into pynari, rather than loading an
  ANARI device library at runtime: configure with
  `-DPYNARI_EMBED_BARNEY=ON -DPYNARI_BARNEY_SOURCE_DIR=<barney-dir>`.
  For the Vulkan version, use a checkout of `barney-vkn` for
  `<barney-dir>`, and add `-DPYNARI_EMBED_BARNEY_BACKENDS=vulkan
  -DPYNARI_ENABLE_CUDA=OFF`. This also requires CMake 4.0, the Vulkan
  headers and loader, and the `slangc` compiler. On Macs, use a checkout
  of `barney-metal`; this requires `slangc`, and Xcode with its
  Metal toolchain.

- To *install*: once built with cmake, do a `make install`. If you
  can't install system-wide, make sure your `PYTHONPATH` environment
  variable points to where the just built library resides. If python
  doesn't find pynari, check your `PYTHONPATH`.

For how to build the wheels, see
[WHEELS.md](https://github.com/ingowald/pynari/blob/main/WHEELS.md).

# Samples

`pynari` currently comes with a few simple samples to test and
demonstrate capabilities. Note that what actual images get rendered
will depend very much on what actual ANARI implementation you're going
to use - the ANARI API only describes *how* a world is specified, it
doesn't guarantee that all backends will render that in exactly the
same way. For the below screenshots I have used `barney/(B)ANARI`;
other backends may result in different results.

## Sample 1: A simple (bent) quad made of two triangles

https://github.com/ingowald/pynari/blob/main/samples/sample01.py

Mainly tests that 'triangle' geometry exists, and that the backend can
create/set Camera, World, and render a Frame.

![Sample 1: two triangles](https://raw.githubusercontent.com/ingowald/pynari/main/samples/sample01.jpg)

## Sample 2: A python version of Pete Shirley's "Ray Tracing in One Weekend" Scene

https://github.com/ingowald/pynari/blob/main/samples/sample02.py

Mainly added for fun (and as tribute to Pete's work!), but also very
useful in testing different material configurations for the ANARI
`physicallyBased` material (Glass, Metal, Lambertian), and whether the
renderer can actually handle such effects. Also useful to test ANARI
`sphere` geometry.

![Sample 2: Ray Tracing in One Weekend](https://raw.githubusercontent.com/ingowald/pynari/main/samples/sample02.jpg)

## Sample 3: A tiny structured volume

https://github.com/ingowald/pynari/blob/main/samples/sample03.py

Mainly added to test structured volume data based volume rendering.
In order to avoid any dependencies on external data files the created
volume is tiny (just a 4x4x4 brick of 0/1 voxels), but it does set up
both `transferFunction1D` volume and `structuredRegular` spatial
field. If the renderer can handle those, it can probably also handle
larger data.

![Sample 3: structured volume](https://raw.githubusercontent.com/ingowald/pynari/main/samples/sample03.jpg)

If you do happen to have a copy of the "magnetic" volume data set
(`magnetic-512-volume.raw`) lying around in your current working dir,
you can also run `sample03.py -m` to get this:

![Sample 3: magnetic data set](https://raw.githubusercontent.com/ingowald/pynari/main/samples/sample03-magnetic.jpg)


## Sample 4: ANARI 'curves' geometry

https://github.com/ingowald/pynari/blob/main/samples/sample04.py

Added to test 'curves' with per-vertex radius. Creates a set of
different cubic curves, approximates them with linear (per-vertex)
curve segments, and creates appropriate ANARI 'curve' geometry.

![Sample 4: curves](https://raw.githubusercontent.com/ingowald/pynari/main/samples/sample04.jpg)


## Sample 5: ANARI PBR material test grid

https://github.com/ingowald/pynari/blob/main/samples/sample05.py

Simple "materials-test" setup with a grid of spheres that use a PBR material,
with roughness and metallicness varying across those spheres.

![Sample 5: PBR material grid](https://raw.githubusercontent.com/ingowald/pynari/main/samples/sample05.jpg)


## Sample 6: MPI Data-Parallel ANARI Example

https://github.com/ingowald/pynari/blob/main/samples/sample06.py

MPI-Data Parallel Rendering test. Requires to be started with MPI, and
to use a "Data Parallel ANARI" capable ANARI device (such as
`barney` or `ptc`). This also requires the `mpi4py` package, and a
separately installed, MPI-enabled ANARI device; the barney that can be
embedded into pynari does not have MPI support. Here is an example of
running with 6 ranks, using barney:

```
mpirun -x ANARI_LIBRARY=barney -n 6 python3 samples/sample06.py -o sample06.jpg
```

![Sample 6: MPI data-parallel rendering](https://raw.githubusercontent.com/ingowald/pynari/main/samples/sample06.jpg)

## Sample 7: Transparent curves

https://github.com/ingowald/pynari/blob/main/samples/sample07.py

Renders opaque spheres inside semi-transparent 'curve' geometry. Note
that in ANARI a material's `opacity` is ignored unless its `alphaMode`
is set to, e.g., `blend`.

![Sample 7: transparent curves](https://raw.githubusercontent.com/ingowald/pynari/main/samples/sample07.jpg)

## "Ray Tracing in One Weekend" final scene, following the book

https://github.com/ingowald/pynari/blob/main/samples/rtow-final-scene.py

I generated this sample using Claude (Claude Code, with Claude Opus 5.5),
with the prompt:

> generate me a pynari version of the pete shirley RTOW scene

A second take on the scene from Sample 2 that stays closer to the book:
defocus blur, the book's sky gradient as an `hdri` light, its sphere
placement, and randomized metal fuzz. Uses a single `sphere` geometry per
material type, with per-primitive colors and attributes.

```
python3 samples/rtow-final-scene.py -o rtow.jpg
```

![Ray Tracing in One Weekend, final scene](https://raw.githubusercontent.com/ingowald/pynari/main/samples/rtow-final-scene.jpg)


## Interactive glTF viewer

https://github.com/ingowald/pynari/blob/main/samples/interactive/gltf_viewer.py

I generated this sample, including its glTF loader, using Claude (Claude
Code, with Claude Opus 5.5), with the prompt:

> write me a pynari script that can load the gltf helmet and render it with pynari

Loads a glTF 2.0 file (`.glb` or `.gltf`) and renders it with an orbit
camera, or straight to a file. Tests `image2D` samplers on the
`physicallyBased` material (base color, metallic, roughness, emissive, and
normal maps), `transform` instances, and `hdri` lights. Only needs `numpy`
and `pillow` on top of pynari (and `tkinter` for the window).

```
python3 samples/interactive/gltf_viewer.py [model.glb]
python3 samples/interactive/gltf_viewer.py [model.glb] -o out.png
```

Without a model it downloads Khronos' `DamagedHelmet` (3.8 MB). That model is
not part of pynari, and is licensed for non-commercial use only (CC BY-NC 4.0).

## Interactive miniScene viewer

https://github.com/ingowald/pynari/blob/main/samples/interactive/mini_viewer.py

I generated this sample using Claude (Claude Code, with Claude Opus 5.5),
with the prompt:

> write me a sample that uses the miniscene package to load the
> ~/mini/ls.mini model, and renders it with pynari, similar to the gltf
> viewer

Loads a [miniScene](https://github.com/ingowald/miniScene) `.mini` file, and
renders it in the same window as the glTF viewer, or straight to a file.
Tests large, heavily instanced scenes, alpha masks, and `directional` and
`hdri` lights. Needs `miniscene`, `numpy`, and `pillow` on top of pynari (and
`tkinter` for the window).

```
pip install miniscene
python3 samples/interactive/mini_viewer.py [model.mini]
python3 samples/interactive/mini_viewer.py [model.mini] -o out.jpg
```

Without a model it looks for the PBRT landscape in `~/mini/ls.mini`. That
model is not part of pynari; it has 28 million unique triangles, and 4.3
billion with instancing.

![PBRT landscape](https://raw.githubusercontent.com/ingowald/pynari/main/samples/interactive/mini_viewer.jpg)

## Other samples

The `samples` directory also contains smaller samples for individual
features, such as cones, cylinders, textures, depth of field, HDRI
lighting, isosurfaces, and unstructured volumes.

# Interactive Sample Viewer

## Prerequisites

You'll need pynari, either through `pip` or through a local build (see
above), as well as some external python packages:

```
pip install glfw pyopengl simpleitk dearpygui
```

## Running

```
cd viewer
python3 anari_viewer.py
```

To view a different scene, edit `main()` in `anari_viewer.py`.
