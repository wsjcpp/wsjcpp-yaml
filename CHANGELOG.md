# sea5kg-yaml Changelog

All notable changes to sea5kg-yaml project will be documented in this file.

The format is based on [Keep a Changelog](http://keepachangelog.com/)
and this project adheres to [Semantic Versioning](http://semver.org/).

## [v0.3.0] - 2027-01-01 (2027 Jan 1)

- Moved from wsjcpp-yaml to sea5kg-yaml and renamed all.
- Document diff & patch (closes #21): Added yaml1.diff(yaml0) to compute granular changes (by key, index, sequence_key, or as sets) with human-readable output (to_string()). Added yaml0.apply(change) to apply all or selected changes, along with insert_element(i, node).
- Block scalars support (closes #6): Added parsing for literal (|) and folded (>) block scalars, including chomping indicators (-/+) and explicit indentation. Original formatting is preserved on write until modified programmatically (checked via is_block()).
- Flow collections support (closes #17, #44): Added parsing for nested bracketed sequences and mappings ([...], {...}), including multiline wrapping, comments, and duplicate key detection. Original formatting is preserved until modified (is_flow(), flow_text()). Note: collections as mapping keys are not supported yet.
- Cursor node path: Implemented get_current_node_path() to return the path from the root to the current node (e.g., server/ports[1]).

## [v0.2.0] - 2026-12-29 (2026 Dec 29)

### Highlights

• 10x+ Faster Parsing: Added internal indexing for mappings — reading 18,000-element documents now takes a fraction of a second instead of 10s.
• New Plain-Value API: Introduced wsjcpp::yaml_value along with wsjcpp::parse() and wsjcpp::to_string() for fast, lightweight data manipulation.
• Smart Cursor Navigation: Chained assignments like yaml["map"]["arr"][0].val("x") now automatically create missing intermediate nodes (#40).
• Byte-for-Byte Formatting Preservation: The writer now keeps --- / ... markers, comment spacing, empty []/{} blocks, and automatically quotes ambiguous strings.

### Breaking Changes & Fixes

• Renamed setLogger to set_logger and made the library silent (parser no longer throws).
• Strict type checking in cursor getters (val_int() no longer accepts quoted strings like "123"), plus new is_*() type helpers (#46).
• set_element now replaces existing keys instead of throwing, and clear() leaves an empty root.
• Fixed indentation calculation, float serialization (2.0 instead of 2.), and eliminated global symbol leaks outside namespace wsjcpp.

## [v0.1.11] - 2026-12-25 (2026 Dec 25)

### Added
- **New block-based YAML parser** (closes #33, #36, #45):
  - Supports mapping, array, and scalar roots, `---`/`...` markers, and key-aligned lists.
  - Handles complex/quoted keys, `? key` / `: value` pairs, PyYAML-style wrapped scalars, and nested list items (`- name: one`, `- - 1`).
  - Preserves array-in-array round-tripping.
  - Reports line-numbered errors (including duplicate keys) silently without throwing or printing.
  - Known limits: block scalars (`|`/`>`) and inline flow collections (`[a, b]` stays a string) are not yet supported.
- **YAML test corpus workflow**: Unsolved test files live in `src/tests/data/corpus` and move to `src/tests/data/fixed` once passing, verified by `test_fixed` without Python (23 passing, 4 remaining).

### Fixed
- **Scalar parsing & escaping**: Added support for all double-quoted escapes, single quotes, quotes inside plain values, `#` comments only after whitespace, and UTF-8 BOM, preserving escape styles on output.
- Empty line handling issues (closes #30).
- Relative paths in tests and a memory leak in the test suite.

## [v0.1.10] - 2025-12-30 (2025 Dec 30)

- Downgrade min c++ standart to C++11
- Fixed #38: TODO escaping names
- Fixed #24: Auto detect quotes on set_value set_name
- Fixed #30: fixing pushing after empty lines

## [v0.1.9] - 2025-12-18 (2025 Dec 18)

- Migrated unit-tests.wsjcpp to ctest
- Fixed config for .github actions

## [v0.1.8] - 2025-06-03 (2025 Jun 3)

- Fixed #35 Add val_float / val_double
- Start migrating tests to cmake tests
- Updated copyright
- Fix for c++ builder 12.2
- Make compatible code with compiler bcc32 C++ Builder
- Redesign unit-test from unit-tests.wsjcpp/src/unit_test_yaml_parser_comments.cpp to src/tests/test_parser_comments.cpp
- Removed .travis.yml
- Prepare tests for #33

## [v0.1.7] - 2022-01-12 (2022 Jan 12)

- Make compatible code with `msvc2015x86`
- Added script `msvc2015x86_build_simple.bat`
- All logging will be use a `yaml_logger`. Like a `yaml.setLogger(pLogger);`

## [v0.1.6] - 2022-01-08 (2022 Jan 8)

- Fixed #29 Problem with lost empty line
- Fixed #27 renamed 'intent' to 'indent'
