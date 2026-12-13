# gets installed as pynari/__init__.py for pip packages (see
# CMakeLists.txt); re-exports everything the native module provides
# (functions as well as all the anari type and wait-mask constants)


def _check_packages():
    """'pynari', 'pynari-vulkan', and 'pynari-metal' all install into this same
    directory, so warn if more than one is installed (pip itself doesn't)"""
    import warnings
    from importlib import metadata

    installed = []
    for name in ("pynari", "pynari-vulkan", "pynari-metal"):
        try:
            metadata.version(name)
            installed.append(name)
        except metadata.PackageNotFoundError:
            pass
    if len(installed) < 2:
        return
    warnings.warn(
        f"{' and '.join(repr(name) for name in installed)} are all installed, "
        "but they overwrite each other's files. Please uninstall all of them, "
        "then install only the one you want: "
        f"'pip uninstall {' '.join(installed)}'",
        stacklevel=3,
    )


_check_packages()
del _check_packages

try:
    from .pynari import *
except ImportError as e:
    # 'pynari-vulkan' needs the vulkan loader, which can't be part of a wheel
    if "libvulkan" in str(e):
        raise ImportError(
            f"{e}\npynari-vulkan requires the vulkan loader; please install it "
            "(eg, 'apt install libvulkan1' or 'dnf install vulkan-loader')"
        ) from e
    raise
