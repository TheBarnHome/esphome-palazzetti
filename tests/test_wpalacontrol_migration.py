"""Keep legacy-device migration documented as a deliberate, read-only-first operation."""

from pathlib import Path


ROOT = Path(__file__).parents[1]


def test_migration_requires_explicit_destructive_approval_and_recovery() -> None:
    document = (ROOT / "docs" / "wpalacontrol-migration.md").read_text()
    assert "explicit approval" in document
    assert "physical access" in document
    assert "Do not retry automatically" in document


def test_migration_keeps_initial_image_read_only() -> None:
    document = (ROOT / "docs" / "wpalacontrol-migration.md").read_text()
    assert "control_enabled: false" in document
    assert "Do not add a `web_server:` or controls" in document
