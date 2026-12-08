"""Prevent documentation from silently turning pre-alpha work into a release claim."""

from pathlib import Path


ROOT = Path(__file__).parents[1]


def test_release_gates_keep_hardware_and_provenance_gated() -> None:
    gates = (ROOT / "docs" / "release-readiness.md").read_text()
    assert "**Partially resolved**" in gates
    assert "clean-room review" in gates
    assert "**Pending**" in gates
    assert "**Implemented; bounded Hydro 16 tests**" in gates
    assert "**Deployed; HTTP auth optional**" in gates
    assert "not release-ready" in gates
