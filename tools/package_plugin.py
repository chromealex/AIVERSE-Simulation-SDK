#!/usr/bin/env python3
"""Packs the built Studio plugin (studio/build.mjs output) into the catalog ZIP.

  python3 tools/package_plugin.py <build dir> <out.zip>

Layout: simulation-sdk/plugin.json and simulation-sdk/<files listed in it>, as the AIVERSE Studio plugin manager
expects. Fixed timestamps and order, so the same inputs give the same bytes. Prints size and SHA-256 for the
AIVERSE-PACKAGES listing (builds[].size, builds[].sha256, target aiverse-studio-plugin-1)."""
import hashlib
import json
import sys
import zipfile
from pathlib import Path


def main(build, out):
    build, out = Path(build), Path(out)
    manifest = json.loads((build / "plugin.json").read_text(encoding="utf-8"))
    plugin_id = manifest["id"]
    names = ["plugin.json", *sorted(manifest["files"])]
    for name, sha in manifest["files"].items():
        if hashlib.sha256((build / name).read_bytes()).hexdigest() != sha:
            raise SystemExit("hash mismatch for " + name)
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for name in names:
            info = zipfile.ZipInfo(f"{plugin_id}/{name}", date_time=(2026, 1, 1, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            z.writestr(info, (build / name).read_bytes())
    data = out.read_bytes()
    print(json.dumps({"archive": out.name, "version": manifest["version"], "size": len(data),
                      "sha256": hashlib.sha256(data).hexdigest()}))


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    main(*sys.argv[1:])
