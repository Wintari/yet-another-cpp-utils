#!/usr/bin/env python3
"""Run cppcheck with the hub C++ template profile against compile_commands.json."""

from __future__ import annotations

import argparse
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent


def main() -> int:
    parser = argparse.ArgumentParser(description="Run cppcheck with the template profile.")
    parser.add_argument("--build-dir", default="build", help="Directory containing compile_commands.json (default: build)")
    parser.add_argument("--profile", default=str(HERE / "cppcheckProfile.json"), help="Path to the JSON profile")
    parser.add_argument("--jobs", type=int, default=0, help="Parallel jobs; 0 = auto")
    args = parser.parse_args()

    profile_path = Path(args.profile).resolve()
    try:
        profile = json.loads(profile_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        print(f"runCppcheck: cannot read profile {profile_path}: {error}", file=sys.stderr)
        return 2

    build_dir = Path(args.build_dir).resolve()
    compile_commands = build_dir / "compile_commands.json"
    if not compile_commands.is_file():
        print(f"runCppcheck: {compile_commands} not found.", file=sys.stderr)
        print("Generate it first: cmake -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON", file=sys.stderr)
        return 2

    try:
        entries = json.loads(compile_commands.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        print(f"runCppcheck: cannot read {compile_commands}: {error}", file=sys.stderr)
        return 2
    filtered_entries = [
        entry
        for entry in entries
        if "compileFail" not in Path(entry["file"]).parts and "installConsumer" not in Path(entry["file"]).parts
    ]
    if not filtered_entries:
        print("runCppcheck: no non-compile-fail translation units found.", file=sys.stderr)
        return 2
    filtered_compile_commands = build_dir / "compile_commands.filtered.json"
    filtered_compile_commands.write_text(json.dumps(filtered_entries), encoding="utf-8")

    cppcheck = shutil.which("cppcheck")
    if not cppcheck:
        print("runCppcheck: cppcheck not found in PATH (winget install Cppcheck.Cppcheck).", file=sys.stderr)
        return 2

    suppressions = (profile_path.parent / profile.get("suppressions", "cppcheckSuppressions.txt")).resolve()
    if not suppressions.is_file():
        print(f"runCppcheck: suppressions file not found: {suppressions}", file=sys.stderr)
        return 2

    jobs = args.jobs or (os.cpu_count() or 1)
    command = [
        cppcheck,
        f"--project={filtered_compile_commands}",
        f"--std={profile.get('std', 'c++20')}",
        f"--enable={profile.get('enable', 'warning,style,performance,portability')}",
        "--inline-suppr",
        f"--suppressions-list={suppressions}",
        "--error-exitcode=1",
        f"--template={profile.get('template', '{file}:{line}:{severity}:{id}:{message}')}",
        f"--check-level={profile.get('checkLevel', 'normal')}",
        f"-j{jobs}",
    ]
    if profile.get("inconclusive"):
        command.append("--inconclusive")
    command.extend(profile.get("extraArgs", []))

    print("Running:", " ".join(command), flush=True)
    return subprocess.run(command).returncode


if __name__ == "__main__":
    raise SystemExit(main())
