# Upstream licensing status

## Audit record

| Repository | Audited commit | Evidence | Result |
| --- | --- | --- | --- |
| `Domochip/Palazzetti` | `4eb022a984cbecc0a66bedc74cd683efe65f3811` | tracked file list, `library.properties`, `library.json`, source headers | No `LICENSE`, `COPYING`, `NOTICE`, or license/copyright header found |
| `Domochip/WPalaControl` | `3225541a2df61738fc7e4e651af5deb59ff4a7af` | tracked file list, README, source headers/history path check | No `LICENSE`, `COPYING`, `NOTICE`, or license/copyright header found |

An absent license is not permission to copy, modify or redistribute source, documentation, web assets, protocol captures or hardware designs. This repository therefore contains no vendored Domochip code, images, schematics or assets.

## Required before public release

1. Obtain an explicit upstream license/permission for each intended reuse, or avoid that material completely.
2. Review any independently implemented protocol code for clean-room provenance.
3. Preserve required author attribution and license notices in `NOTICE` and release artifacts.
4. **Completed 2026-12-08:** the repository's original material is licensed under GPL-3.0-or-later in the root `LICENSE`, compatible with ESPHome's GPLv3 C++ runtime.

This project license does not supply permission for third-party upstream material. Until the remaining provenance steps are complete, this repository remains pre-alpha research/development material and must not be represented as a redistributable replacement for either upstream project.
