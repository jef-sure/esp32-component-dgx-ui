#!/usr/bin/env python3
"""
set_version.py release X.Y.Z | registry X.Y.Z: the versions the repository names, written in every place at once, so
that none stays behind. check_docs.py holds the pages to them.

    release X.Y.Z    the version of the tree: "version" of idf_component.yml, "Version X.Y.Z" of the pages, and the
                     tag in the full addresses of the pages, github.com/.../blob/X.Y.Z/ and raw.githubusercontent.com
    registry X.Y.Z   the version a reader installs, the newest in the ESP Component Registry: every line that asks for
                     jef-sure/dgx-ui with ^, in the pages and in the manifests of the examples, and the README's word
                     of what the registry has

A release that goes to the registry runs both with its version; one that does not runs release alone, and registry
when the version is uploaded. It runs from any folder of the repository and changes only files git knows, but
CHANGES.md and the tests; it prints each file it changed.
"""
import os
import re
import subprocess
import sys

VERSION = r"\d+\.\d+\.\d+"
REPOSITORY = "jef-sure/esp32-component-dgx-ui"
# the version of the tree
TREE = [
    (re.compile(rf"(\b(?:Version|Версия) ){VERSION}\b"), r"\g<1>{v}"),
    (re.compile(rf"(github\.com/{REPOSITORY}/blob/){VERSION}/"), r"\g<1>{v}/"),
    (re.compile(rf"(raw\.githubusercontent\.com/{REPOSITORY}/){VERSION}/"), r"\g<1>{v}/"),
]
# the version a reader installs: a line of a manifest, `jef-sure/dgx-ui: "^X"`, and of add-dependency, `jef-sure/dgx-ui^X`;
# the README's word of the registry
INSTALL = re.compile(rf'(jef-sure/dgx-ui(?:\^|"?:\s*"\^)){VERSION}')
REGISTRY = re.compile(rf"(\b(?:at|в версии) ){VERSION}(: (?:the registry|в реестр))")


def tracked(root):
    """The pages and the manifests of the examples git knows, or, in a tree of no git (a package unpacked), those on the
    disk but under build/ and managed_components/: not CHANGES.md, the plans or the tests."""
    listed = subprocess.run(["git", "-C", root, "ls-files"], capture_output=True, text=True)
    if listed.returncode == 0:
        names = listed.stdout.split("\n")
    else:
        names = []
        for top, folders, files in os.walk(root):
            folders[:] = [folder for folder in folders if folder not in ("build", "managed_components", ".git")]
            names += [os.path.relpath(os.path.join(top, name), root).replace(os.sep, "/") for name in files]
    return [name for name in names if name and not name.startswith("test/") and not name.startswith("PLAN") and name != "CHANGES.md" and
            (name.endswith(".md") or (name.startswith("examples/") and name.endswith("/main/idf_component.yml")))]


def main():
    if len(sys.argv) != 3 or sys.argv[1] not in ("release", "registry") or not re.fullmatch(VERSION, sys.argv[2]):
        sys.exit(__doc__)
    what, version = sys.argv[1:]
    root = subprocess.run(["git", "rev-parse", "--show-toplevel"], capture_output=True, text=True, check=True).stdout.strip()
    rules = TREE if what == "release" else [(INSTALL, r"\g<1>{v}"), (REGISTRY, r"\g<1>{v}\g<2>")]
    changed = []
    for name in tracked(root) + (["idf_component.yml"] if what == "release" else []):
        path = os.path.join(root, name)
        with open(path, encoding="utf-8") as source:
            text = source.read()
        new = text
        if name == "idf_component.yml":
            new = re.sub(rf'^version: "{VERSION}"', f'version: "{version}"', new, count=1, flags=re.M)
        else:
            for pattern, replacement in rules:
                new = pattern.sub(replacement.replace("{v}", version), new)
        if new != text:
            with open(path, "w", encoding="utf-8") as out:
                out.write(new)
            changed.append(name)
    print("\n".join(changed) if changed else "nothing to change")


if __name__ == "__main__":
    main()
