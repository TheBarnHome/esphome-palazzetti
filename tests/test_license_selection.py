"""License selection must stay explicit without masking provenance limits."""

from pathlib import Path


ROOT = Path(__file__).parents[1]


def test_project_license_is_gpl_compatible_with_esphome_runtime() -> None:
    license_text = (ROOT / "LICENSE").read_text()
    assert "SPDX-License-Identifier: GPL-3.0-or-later" in license_text
    assert "GNU GENERAL PUBLIC LICENSE" in license_text


def test_license_selection_does_not_claim_upstream_permission() -> None:
    status = (ROOT / "docs" / "LICENSE-STATUS.md").read_text()
    assert "does not supply permission" in status
    assert "clean-room provenance" in status
