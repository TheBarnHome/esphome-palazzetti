"""Regression checks for the audited public API inventory."""

from pathlib import Path


ROOT = Path(__file__).parents[1]
MATRIX = (ROOT / "docs" / "feature-matrix.md").read_text()


def test_all_public_mutating_methods_are_accounted_for() -> None:
    """Sensitive upstream methods must stay visible in the safety review."""
    for method in (
        "switchOn",
        "switchOff",
        "setParameter",
        "setHiddenParameter",
        "writeData",
        "setChronoPrg",
        "setDateTime",
    ):
        assert method in MATRIX


def test_feature_matrix_never_claims_hardware_validation() -> None:
    assert "Hardware tested | Not tested" in (ROOT / "README.md").read_text()
    assert "not protocol/electrical/hardware validation" in (ROOT / "PROGRESS.md").read_text()
