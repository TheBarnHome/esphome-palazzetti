"""Prevent documentation from silently turning pre-alpha work into a release claim."""

from pathlib import Path


ROOT = Path(__file__).parents[1]


def test_release_gates_keep_hardware_and_license_blocked() -> None:
    gates = (ROOT / "docs" / "release-readiness.md").read_text()
    assert "**Blocked**" in gates
    assert "**Pending**" in gates
    assert "**Not exposed**" in gates
    assert "not release-ready" in gates
