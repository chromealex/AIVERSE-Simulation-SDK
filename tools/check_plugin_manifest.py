#!/usr/bin/env python3
"""Checks studio/plugin.json, the source manifest of the Simulation SDK Studio plugin.

The package step (stage Q4) adds "files" with SHA-256 values; everything else is fixed here.
Rules follow the AIVERSE Studio plugin format aiverse-studio-plugin-1."""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RANGE = re.compile(r"(>=|>|<=|<|=)\d+\.\d+\.\d+")
LANGS = {"ru", "de", "es", "fr", "pt-BR", "ja", "ko", "zh-CN"}


def check(m, cmake_version):
    errors = []
    def need(ok, what):
        if not ok:
            errors.append(what)
    need(m.get("abi") == "aiverse-studio-plugin-1", "abi")
    need(m.get("id") == "simulation-sdk", "id")
    need(re.fullmatch(r"\d+\.\d+\.\d+", str(m.get("version"))) is not None, "version")
    need(m.get("version") == cmake_version, "version must match CMakeLists.txt project version")
    studio = m.get("studio", "")
    need(isinstance(studio, str) and studio.split() and all(RANGE.fullmatch(p) for p in studio.split()), "studio range")
    need(studio == ">=4.0.0 <6.0.0", "Studio release range must cover 4.x and 5.x only")
    need(m.get("minApiVersion") == "5.0", "shared Studio API must start at 5.0")
    need(m.get("trust") == "sandboxed", "trust must be sandboxed (no native module)")
    entry = m.get("entry") or {}
    need(set(entry) == {"ui"} and entry["ui"] == "main.js", "entry: ui main.js only (a sandboxed frame gets one module)")
    need("files" not in m, "files are added by the package step")
    windows = (m.get("contributes") or {}).get("windows") or []
    need(len(windows) == 1 and set(windows[0].get("titles", {})) == LANGS, "one window with titles in 8 languages")
    ops = (m.get("contributes") or {}).get("ops") or []
    names = [op.get("name") for op in ops]
    need(names == ["simulation_sdk_run", "simulation_sdk_compare", "simulation_sdk_examples"], "ops: run, compare, examples")
    need(all(isinstance(op.get("description"), str) and 0 < len(op["description"]) <= 1024
             and isinstance(op.get("schema"), dict) and op["schema"].get("type") == "object" for op in ops),
         "each op has a description (<= 1024 chars) and an object schema")
    return errors


def main():
    manifest = json.loads((ROOT / "studio" / "plugin.json").read_text(encoding="utf-8"))
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    version = re.search(r"project\(\s*AiverseSimulation\s+VERSION\s+(\d+\.\d+\.\d+)", cmake)
    errors = check(manifest, version.group(1) if version else None)
    for e in errors:
        print("plugin manifest:", e)
    print("plugin manifest:", "ok" if not errors else f"{len(errors)} error(s)")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
