#!/usr/bin/env python3
"""Creates the source tree that the 'pynari-vulkan' or 'pynari-metal'
wheels get built from.

    make-variant-source.py <vulkan|metal> <output-dir>

These are the same code as 'pynari', and also get imported as 'pynari'; they
only embed another renderer (barney-vkn or barney-metal instead of barney).
But python packaging does not allow for choosing a package's name at build
time, so this copies what is needed for building a wheel, and changes the
package's metadata in that copy. Used by the wheel build scripts. An output
directory from an earlier run gets replaced.
"""
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# what it takes to build a wheel
SOURCES = ["CMakeLists.txt", "pyproject.toml", "pynari", "external"]

# per variant: name of its renderer's API, and what else to replace
VARIANTS = {
    # vulkanite requires this cmake. scikit-build-core downloads a suitable
    # one if the installed one is too old
    "vulkan": ("Vulkan", [('cmake.version = ">=3.28"', 'cmake.version = ">=4.0"')]),
    "metal": ("Metal", []),
}


def replacements(variant):
    api, others = VARIANTS[variant]
    return [
        ('name = "pynari"', f'name = "pynari-{variant}"'),
        ('description = "Python bindings for the Khronos ANARI rendering API"',
         'description = "Python bindings for the Khronos ANARI rendering API, '
         f'with a built-in {api} ray tracing renderer"'),
        ('readme = "README.md"', f'readme = "README-{variant}.md"'),
    ] + others


def main():
    if len(sys.argv) != 3 or sys.argv[1] not in VARIANTS:
        sys.exit(__doc__)
    variant = sys.argv[1]
    marker = f".pynari-{variant}-source"
    out = Path(sys.argv[2]).resolve()
    if out == ROOT or out in ROOT.parents:
        sys.exit(f"refusing to write to {out}")
    if out.exists():
        # never delete anything that this script did not create
        if not (out / marker).exists() and any(out.iterdir()):
            sys.exit(f"{out} exists, and was not created by this script")
        shutil.rmtree(out)
    out.mkdir(parents=True)
    (out / marker).touch()

    ignore = shutil.ignore_patterns("__pycache__", ".git", "*~", "#*#")
    for name in SOURCES + [f"README-{variant}.md"]:
        src = ROOT / name
        if src.is_dir():
            shutil.copytree(src, out / name, ignore=ignore)
        else:
            shutil.copy2(src, out / name)

    pyproject = out / "pyproject.toml"
    text = pyproject.read_text(encoding="utf-8")
    for old, new in replacements(variant):
        if text.count(old) != 1:
            sys.exit(f"expected exactly one '{old}' in pyproject.toml; "
                     "please update scripts/make-variant-source.py")
        text = text.replace(old, new)
    pyproject.write_text(text, encoding="utf-8")
    print(f"created pynari-{variant} sources in {out}")


if __name__ == "__main__":
    main()
