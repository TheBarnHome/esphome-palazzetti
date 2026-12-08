"""Build and execute the standalone C++ Fumis frame/parser tests."""

from __future__ import annotations

from pathlib import Path
import subprocess


ROOT = Path(__file__).parents[1]


def _build_and_run(source_name: str) -> None:
    executable = ROOT / ".build" / source_name.removesuffix(".cpp")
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
            str(ROOT / "tests" / "cpp" / source_name),
            "-o",
            str(executable),
        ],
        check=True,
    )
    subprocess.run([str(executable)], check=True)


def test_fumis_frame_and_parser() -> None:
    """The protocol primitives must work outside Arduino/ESPHome."""
    _build_and_run("test_fumis_frame.cpp")


def test_command_arbiter_safety_contract() -> None:
    """Admission, expiry and no-replay policy must remain host-verifiable."""
    _build_and_run("test_command_arbiter.cpp")
