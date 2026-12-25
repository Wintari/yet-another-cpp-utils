#!/usr/bin/env python3
"""Run clang-tidy for every build translation unit except compile-fail probes."""

from __future__ import annotations

import argparse
import json
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent


def main() -> int:
    parser = argparse.ArgumentParser(description="Run clang-tidy for translation units from compile_commands.json.")
    parser.add_argument("--build-dir", default="build", help="Directory containing compile_commands.json (default: build)")
    parser.add_argument("--clang-tidy", default="clang-tidy", help="clang-tidy executable to run (default: clang-tidy)")
    args = parser.parse_args()

    tidy = shutil.which(args.clang_tidy)
    if not tidy:
        print(f"runClangTidy: {args.clang_tidy} not found in PATH.", file=sys.stderr)
        return 2
    build_dir = Path(args.build_dir).resolve()
    compile_commands = build_dir / "compile_commands.json"
    if not compile_commands.is_file():
        print(f"runClangTidy: {compile_commands} not found.", file=sys.stderr)
        print("Generate it first: cmake -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON", file=sys.stderr)
        return 2
    try:
        entries = json.loads(compile_commands.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        print(f"runClangTidy: cannot read {compile_commands}: {error}", file=sys.stderr)
        return 2

    sources = [
        entry["file"]
        for entry in entries
        if "compileFail" not in Path(entry["file"]).parts and "installConsumer" not in Path(entry["file"]).parts
    ]
    if not sources:
        print("runClangTidy: no translation units found in compile_commands.json.", file=sys.stderr)
        return 2

    command = [tidy, "-p", str(build_dir), *sources, "--warnings-as-errors=*"]
    print(f"Running clang-tidy on {len(sources)} translation units", flush=True)
    return subprocess.run(command, cwd=HERE).returncode


if __name__ == "__main__":
    raise SystemExit(main())
