# `pynari-vulkan` - pyNARI with a Vulkan renderer

[pyNARI](https://github.com/ingowald/pynari) is a thin python wrapper
over the Khronos [ANARI](https://registry.khronos.org/ANARI/) API for 3D
rendering. This package is the same as
[`pynari`](https://pypi.org/project/pynari/), except for the renderer
that is built into it:

| Package         | Built-in renderer (as of 1.5.1) | Runs on |
|-----------------|---------------------------------|---------|
| `pynari`        | [barney](https://github.com/NVIDIA/barney) 1.5.0 | NVIDIA GPUs (OptiX); CPU if there is none |
| `pynari-vulkan` | [barney-vkn](https://github.com/vulkanite/barney-vkn) 1.5.0, a community port of barney to Vulkan | GPUs of any vendor whose Vulkan driver supports hardware ray tracing |

```
pip install pynari-vulkan
```

Both packages get imported as `pynari`, so the same scripts work with
either:

```python
import pynari as anari
device = anari.newDevice('default')
```

**Only install one of these** (or `pynari-metal`, for Macs). They contain
the same files, so installing more than one breaks them. To switch from one to the other:

```
pip uninstall pynari pynari-vulkan
pip install pynari-vulkan
```

## Requirements

- A GPU with hardware ray tracing, and a Vulkan driver that supports it
  (`VK_KHR_ray_tracing_pipeline` and `VK_KHR_ray_query`). Unlike `pynari`,
  this package can *not* fall back to the CPU; `pynari.has_gpu()` tells
  whether there is a suitable GPU.
- The Vulkan loader. On windows that comes with the graphics driver; on
  linux it may be a separate package, such as `libvulkan1` (Debian,
  Ubuntu) or `vulkan-loader` (Fedora, RHEL).

## Limitations

Compared to `pynari`, the Vulkan renderer does not denoise, and only uses
a single GPU.

Documentation and samples are at https://github.com/ingowald/pynari .
