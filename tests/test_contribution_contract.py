"""Check that contribution and hardware evidence guardrails remain published."""

from pathlib import Path


ROOT = Path(__file__).parents[1]


def test_contributing_keeps_hardware_logs_local_and_requires_authorization() -> None:
    contributing = (ROOT / "CONTRIBUTING.md").read_text()
    assert "hardware-validation.md" not in contributing
    assert "hardware-validation issue form" in contributing
    assert "keep private appliance logs and credentials out of the public repository" in contributing
    assert "Do not add a control entity" in contributing


def test_hardware_issue_form_requires_read_only_safety_declarations() -> None:
    issue_form = (ROOT / ".github" / "ISSUE_TEMPLATE" / "hardware-validation.yml").read_text()
    assert "No command/write endpoint or control action was enabled" in issue_form
    assert "The original controller remained connected and authoritative" in issue_form
