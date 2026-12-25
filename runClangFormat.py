#!/usr/bin/env python3
"""Check formatting for every tracked C++ source and header."""

from __future__ import annotations

import argparse
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent


def trackedSources() -> list[str]:
    result = subprocess.run(
        ["git", "ls-files", "-z", "--", "*.cpp", "*.hpp"],
        cwd=HERE,
        check=True,
        stdout=subprocess.PIPE,
    )
    return [path for path in (item.decode("utf-8") for item in result.stdout.split(b"\0") if item) if (HERE / path).is_file()]


def main() -> int:
    parser = argparse.ArgumentParser(description="Check formatting for every tracked C++ source and header.")
    parser.add_argument("--fix", action="store_true", help="Format files in place instead of checking")
    args = parser.parse_args()

    formatter = shutil.which("clang-format")
    if not formatter:
        print("runClangFormat: clang-format not found in PATH.", file=sys.stderr)
        return 2
    try:
        sources = trackedSources()
    except (OSError, subprocess.CalledProcessError) as error:
        print(f"runClangFormat: cannot list tracked C++ files: {error}", file=sys.stderr)
        return 2
    if not sources:
        print("runClangFormat: git ls-files returned no C++ files.", file=sys.stderr)
        return 2

    command = [formatter, "--style=file"]
    command.extend(["-i"] if args.fix else ["--dry-run", "--Werror"])
    command.extend(sources)
    print(f"Running clang-format on {len(sources)} files", flush=True)
    return subprocess.run(command, cwd=HERE).returncode


if __name__ == "__main__":
    raise SystemExit(main())
