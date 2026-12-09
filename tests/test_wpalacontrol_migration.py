"""Keep private migration evidence out of the public tree."""

from pathlib import Path


ROOT = Path(__file__).parents[1]
README = (ROOT / "README.md").read_text()
GITIGNORE = (ROOT / ".gitignore").read_text()


def test_migration_and_hardware_notes_are_gitignored() -> None:
    for path in (
        "/docs/wpalacontrol-migration.md",
        "/docs/hardware-validation.md",
        "/PROGRESS.md",
    ):
        assert path in GITIGNORE


def test_public_readme_does_not_link_private_migration_records() -> None:
    assert "wpalacontrol-migration.md" not in README
    assert "hardware-validation.md" not in README
