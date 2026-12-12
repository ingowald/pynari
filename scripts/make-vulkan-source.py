#!/usr/bin/env python3
"""Creates the source tree that the 'pynari-vulkan' wheels get built from.

    make-vulkan-source.py <output-dir>

'pynari-vulkan' is the same code as 'pynari', and also gets imported as
'pynari'; it only embeds another renderer (barney-vkn instead of barney).
But python packaging does not allow for choosing a package's name at build
time, so this copies what is needed for building a wheel, and changes the
package's metadata in that copy. Used by the wheel build scripts for both
linux and windows. An output directory from an earlier run gets replaced.
"""
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# what it takes to build a wheel
SOURCES = ["CMakeLists.txt", "pyproject.toml", "pynari", "external"]

REPLACEMENTS = [
    ('name = "pynari"', 'name = "pynari-vulkan"'),
    ('description = "Python bindings for the Khronos ANARI rendering API"',
     'description = "Python bindings for the Khronos ANARI rendering API, '
     'with a built-in Vulkan ray tracing renderer"'),
    ('readme = "README.md"', 'readme = "README-vulkan.md"'),
    # required by vulkanite. scikit-build-core downloads a suitable cmake
    # if the installed one is too old
    ('cmake.version = ">=3.28"', 'cmake.version = ">=4.0"'),
]


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    out = Path(sys.argv[1]).resolve()
    if out == ROOT or out in ROOT.parents:
        sys.exit(f"refusing to write to {out}")
    if out.exists():
        # never delete anything that this script did not create
        if not (out / ".pynari-vulkan-source").exists() and any(out.iterdir()):
            sys.exit(f"{out} exists, and was not created by this script")
        shutil.rmtree(out)
    out.mkdir(parents=True)
    (out / ".pynari-vulkan-source").touch()

    ignore = shutil.ignore_patterns("__pycache__", ".git", "*~", "#*#")
    for name in SOURCES + ["README-vulkan.md"]:
        src = ROOT / name
        if src.is_dir():
            shutil.copytree(src, out / name, ignore=ignore)
        else:
            shutil.copy2(src, out / name)

    pyproject = out / "pyproject.toml"
    text = pyproject.read_text(encoding="utf-8")
    for old, new in REPLACEMENTS:
        if text.count(old) != 1:
            sys.exit(f"expected exactly one '{old}' in pyproject.toml; "
                     "please update scripts/make-vulkan-source.py")
        text = text.replace(old, new)
    pyproject.write_text(text, encoding="utf-8")
    print(f"created pynari-vulkan sources in {out}")


if __name__ == "__main__":
    main()
