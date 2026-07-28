#!/usr/bin/env python3
"""Configure, build, and run Project Arch's test suite via CMake and ctest.

Usage:
    python3 tools/run_tests.py
    python3 tools/run_tests.py --build-dir build --build-type Release
    python3 tools/run_tests.py --clean

Exits non-zero if configuration, the build, or any test fails, so this is
safe to use directly as a CI step.
"""

from __future__ import annotations

import argparse
import shutil
import subprocess
import sys
from pathlib import Path


def find_repo_root(start: Path) -> Path:
    """Walks upward from `start` looking for the top-level CMakeLists.txt."""
    current = start.resolve()
    for candidate in [current, *current.parents]:
        if (candidate / "CMakeLists.txt").is_file():
            return candidate
    raise SystemExit(
        f"Could not find a CMakeLists.txt above {start}; run this from within the Arch repo."
    )


def run_step(description: str, command: list[str], cwd: Path) -> None:
    print(f"\n=== {description} ===")
    print(f"$ {' '.join(command)}")
    result = subprocess.run(command, cwd=cwd)
    if result.returncode != 0:
        raise SystemExit(f"{description} failed (exit code {result.returncode}).")


def main() -> int:
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument(
        "--build-dir",
        default="build",
        help="Build directory, relative to the repo root unless absolute (default: build)",
    )
    parser.add_argument(
        "--build-type",
        default="Debug",
        choices=["Debug", "Release", "RelWithDebInfo", "MinSizeRel"],
        help="CMAKE_BUILD_TYPE to configure with (default: Debug)",
    )
    parser.add_argument(
        "--clean",
        action="store_true",
        help="Remove the build directory before configuring",
    )
    args = parser.parse_args()

    repo_root = find_repo_root(Path(__file__).parent)
    build_dir = Path(args.build_dir)
    if not build_dir.is_absolute():
        build_dir = repo_root / build_dir

    if shutil.which("cmake") is None:
        raise SystemExit(
            "cmake was not found on PATH. Install CMake first; see docs/BUILDING.md."
        )

    if args.clean and build_dir.exists():
        print(f"Removing existing build directory: {build_dir}")
        shutil.rmtree(build_dir)

    run_step(
        "Configure",
        ["cmake", "-B", str(build_dir), "-S", str(repo_root), f"-DCMAKE_BUILD_TYPE={args.build_type}"],
        cwd=repo_root,
    )
    run_step(
        "Build",
        ["cmake", "--build", str(build_dir), "--parallel"],
        cwd=repo_root,
    )
    run_step(
        "Test",
        ["ctest", "--test-dir", str(build_dir), "--output-on-failure"],
        cwd=repo_root,
    )

    print("\nAll steps completed successfully.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
