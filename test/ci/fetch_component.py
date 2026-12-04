#!/usr/bin/env python3
"""
fetch_component.py <name> <version | module> <directory>: a component of jef-sure taken from the ESP Component
Registry, its archive unpacked into <directory>/jef-sure__<name>, the folder printed. "module" is the version of DGX
the preview module of this tree was made on, as the first lines of editor/preview/dgx_ui_preview.js name it: the
tests compare the module's pictures with the computer's, so they run on that DGX.

The registry's archive has no CHECKSUMS.json and no .component_hash; the tests that need one write their own.
"""
import io
import json
import pathlib
import re
import sys
import urllib.request
import zipfile

API = "https://components.espressif.com/api/components/jef-sure/"


def module_dgx():
    """The version of DGX the preview module names."""
    head = (pathlib.Path(__file__).resolve().parents[2] / "editor" / "preview" / "dgx_ui_preview.js").read_text()[:2000]
    found = re.search(r"DGX (\d+\.\d+\.\d+) of the registry", head)
    if not found:
        sys.exit("fetch_component.py: the preview module names no DGX of the registry")
    return found.group(1)


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    name, version, directory = sys.argv[1:]
    if version == "module":
        version = module_dgx()
    with urllib.request.urlopen(API + name, timeout=60) as answer:
        versions = json.load(answer)["versions"]
    url = next((one["url"] for one in versions if one["version"] == version), None)
    if not url:
        sys.exit(f"fetch_component.py: jef-sure/{name} {version} is not in the registry")
    with urllib.request.urlopen(url, timeout=300) as answer:
        archive = zipfile.ZipFile(io.BytesIO(answer.read()))
    folder = pathlib.Path(directory) / f"jef-sure__{name}"
    archive.extractall(folder)
    print(folder.resolve())


if __name__ == "__main__":
    main()
