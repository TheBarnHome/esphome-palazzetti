"""Keep public hardware claims aggregated and clearly bounded."""

from pathlib import Path


ROOT = Path(__file__).parents[1]
README = (ROOT / "README.md").read_text()


def test_readme_limits_hardware_claims_to_the_validated_model() -> None:
    assert "Hardware validation is limited to one Palazzetti Hydro 16 configuration" in README
    assert "Hardware validation | Limited, authorized checks on one Hydro 16 only" in README


def test_readme_omits_private_test_traces_and_unverified_register_ids() -> None:
    for private_detail in (
        "192.168.",
        "MOD=18",
        "Power 5→4",
        "0x2066",
        "0x203C",
    ):
        assert private_detail not in README
    assert "Raw-register diagnostics have unknown semantics and are not validated." in README
