# `pynari-metal` - pyNARI with a Metal renderer, for Macs

[pyNARI](https://github.com/ingowald/pynari) is a thin python wrapper
over the Khronos [ANARI](https://registry.khronos.org/ANARI/) API for 3D
rendering. This package is the same as
[`pynari`](https://pypi.org/project/pynari/), except for the renderer
that is built into it: a port of [barney](https://github.com/NVIDIA/barney)
to Apple's Metal.

```
pip install pynari-metal
```

It also gets imported as `pynari`, so the same scripts work with all
variants of pynari:

```python
import pynari as anari
device = anari.newDevice('default')
```

**Only install one of `pynari`, `pynari-vulkan`, and `pynari-metal`.** They
contain the same files, so installing more than one breaks them. To switch to
this one:

```
pip uninstall pynari pynari-vulkan pynari-metal
pip install pynari-metal
```

## Requirements

A Mac with Apple Silicon (M1 or newer), and macOS 15 or newer. This package
can *not* fall back to the CPU.

## Limitations

Compared to `pynari`, the Metal renderer does not denoise. The first
rendering after installing it takes several seconds longer, because macOS has
to compile the ray tracing code for your GPU.

Documentation and samples are at https://github.com/ingowald/pynari .
