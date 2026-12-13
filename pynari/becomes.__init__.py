# gets installed as pynari/__init__.py for pip packages (see
# CMakeLists.txt); re-exports everything the native module provides
# (functions as well as all the anari type and wait-mask constants)


def _check_packages():
    """'pynari' and 'pynari-vulkan' both install into this same directory,
    so warn if both of them are installed (pip itself doesn't)"""
    import warnings
    from importlib import metadata

    for name in ("pynari", "pynari-vulkan"):
        try:
            metadata.version(name)
        except metadata.PackageNotFoundError:
            return
    warnings.warn(
        "both 'pynari' and 'pynari-vulkan' are installed, but they overwrite "
        "each other's files. Please uninstall both, then install only the one "
        "you want: 'pip uninstall pynari pynari-vulkan'",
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
