# wsjcpp-yaml Changelog

All notable changes to wsjcpp-yaml project will be documented in this file.

The format is based on [Keep a Changelog](http://keepachangelog.com/)
and this project adheres to [Semantic Versioning](http://semver.org/).

## [v0.2.0] - 2026-12-?? (2026 Dec ??)

- Renamed method setLogger to set_logger
- Applied clang-format
- The library is silent and the parser does not throw.
- The nodes: a mapping keeps an index of its elements — `hasElement`, `getElement` and the new
  `find_element` do not walk over all of them: a document of 18000 elements is read in a
  fraction of a second (it took 10 seconds). `setElement` replaces the element a mapping has
  under the name instead of throwing, and gives the element its name and its parent. `[]` and
  `{}` are an array and a mapping without elements, written back as they are. New: `is_null`,
  `is_int64` and `val_int64`, `get_elements` (the children without the empty lines), `clone` (a
  deep copy — a node can not be copied: it owns its children), `append_element_map` and
  `append_element_array`; `clear()` leaves an empty document, not a document without a root.
  The new tests: test_perf_big_map, test_null_and_types, test_set_element_replace
- Writer: preserve file formatting and properly quote generated values
  * Auto-quote strings created in code if they could be misparsed as numbers, booleans, null, or invalid plain scalars (e.g., `setElementValue("port", "9999")` outputs `port: "9999"`). Values read from a file keep their original formatting, while typed `val()` overloads write unquoted primitives.
  * Preserve `---` and `...` document markers as well as spacing before `#` comments (`doc.yml` now round-trips byte-for-byte and moves to `fixed/`).
  * Calculate indentation for generated nodes when attaching them (`setElement`, `appendElement`), propagating it to child nodes.
  * Fix indentation calculation for lines following an inline `--- key: value`.
  * Add `test_write_quotes` and `test_write_read_write` tests to verify quoting and rou
- The layer of values: `wsjcpp::yaml_value` — a document as plain values (`scalar`, `quoted`, `map`, `seq`; `find`, `set`, `remove`, `to_long_long`, `is_null`, `make_map`, `make_sequence`, `make_string`, `make_number`), `wsjcpp::parse(text, root, error)`, `wsjcpp::to_string(root)` (every key and every string in double quotes, a number as it is) and `wsjcpp::quote(text)`. A key that is there already is an error here. The new test: test_value_layer (a snapshot of 18000 files is read and written back in a fraction of a second).
- The cursor makes the element that is not there yet (closes #40): `yaml["n1"].val("n0")` adds the element, `yaml["m"]["n1"].val("n0")` makes the mapping `m` on the way, `yaml["arr"][0].val("n0")` the array; nothing is made until a value is set through the cursor.
- The cursor: `is_int()`, `is_float()`, `is_bool()`, `is_string()` (closes #46) — what the text of the value is; the getters `valInt()`, `valFloat()`, `valDouble()`, `valBool()` take what they say and throw on a value of another kind (a quoted `"123"` is a string now for `valInt()` too). `valBool()` takes `on` and `off` too. A float that is a whole number is written `2.0`, not `2.` (`2.` is not a number for a reader of YAML).
- The helpers `WSJCPP_INT_TO_STR`, `WSJCPP_FLOAT_TO_STR`, `WSJCPP_DOUBLE_TO_STR` are static: the library has no symbol of its own outside `namespace wsjcpp`.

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
- Fixed #24: Auto detect quotes on setValue setName
- Fixed #30: fixing pushing after empty lines

## [v0.1.9] - 2025-12-18 (2025 Dec 18)

- Migrated unit-tests.wsjcpp to ctest
- Fixed config for .github actions

## [v0.1.8] - 2025-06-03 (2025 Jun 3)

- Fixed #35 Add valFloat / valDouble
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
- All logging will be use a `IWsjcppYamlLog`. Like a `yaml.setLogger(pLogger);`

## [v0.1.6] - 2022-01-08 (2022 Jan 8)

- Fixed #29 Problem with lost empty line
- Fixed #27 renamed 'intent' to 'indent'
