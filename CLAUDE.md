# pynari

## Which barney the wheels get built from

`WHEELS.md` has the details, and how to build. In short:

| Wheels | Barney |
|---|---|
| `pynari`, linux and windows | https://github.com/ingowald/barney, **`iw/pynari-wheels`** |
| `pynari`, macOS | barney-metal: https://github.com/ingowald/barney, `iw/metal` (there is no separate repository) |
| `pynari-vulkan`, linux and windows | barney-vulkan: https://github.com/vulkanite/barney-vkn, `main` |

`iw/pynari-wheels` was created from `iw/kill-multi-rtc` at `1f728a9c`, and replaces
it for building wheels. Barney changes that are meant for the wheels go there.
The main branches of barney-metal and barney-vulkan follow it, but by hand:
nothing merges automatically.

So before building wheels, check that both have everything, and tell the user
what is missing:

- barney-metal: `git log --oneline origin/iw/metal..origin/iw/pynari-wheels` in a
  checkout of barney, after `git fetch`
- barney-vulkan: see the sync state in its `doc/VulkanBackend.md`. `git log` is
  not enough there, as some changes get ported instead of merged.

pynari refers to the embedded backends by C++ namespace (`barney_optix`,
`barney_cpu`, `barney_metal`, `barney_vulkan`; see `pynari/Library.cpp`). A barney
that sets `BARNEY_ANARI_LIBRARY_NAME` to anything but `barney` has other
namespaces, and does not link.
