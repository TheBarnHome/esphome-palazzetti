"""Build and execute the standalone C++ Fumis frame/parser tests."""

from __future__ import annotations

from pathlib import Path
import subprocess


ROOT = Path(__file__).parents[1]


def test_fumis_frame_and_parser() -> None:
    """The protocol primitives must work outside Arduino/ESPHome."""
    executable = ROOT / ".build" / "test_fumis_frame"
    executable.parent.mkdir(exist_ok=True)
    subprocess.run(
        [
            "g++",
            "-std=c++20",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-I",
            str(ROOT / "components" / "palazzetti"),
            str(ROOT / "tests" / "cpp" / "test_fumis_frame.cpp"),
            "-o",
            str(executable),
        ],
        check=True,
    )
    subprocess.run([str(executable)], check=True)
