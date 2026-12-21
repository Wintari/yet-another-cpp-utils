# Tasks

## 1. Library integration

- [x] 1.1 Add `cpp_utils_declare_library(expected)` directly in the root `CMakeLists.txt` and wire `libs/expected/CMakeLists.txt` with `cpp_utils_library`, `cpp_utils_add_test` and `cpp_utils_install`; verified CMake configure creates target `cpp_utils::expected`.
- [x] 1.2 Create `libs/expected/include/yautils/expected.hpp` in namespace `yautils`; verified an include compiles as part of the C++20 test target.

## 2. Core API

- [x] 2.1 Implement `Unexpected<ErrorT>`, `UnexpectTag`/`unexpect`, `makeUnexpected`; verified error storage/access in unit tests.
- [x] 2.2 Implement `Expected<ValueT, ErrorT>` state, constrained constructors, observers and accessors (`value`, `error`, `operator*`, `operator->`, `valueOr`, `errorOr`, `emplace`, `swap`); verified value/error state, cv/ref overloads and noexcept contract in tests.
- [x] 2.3 Implement `map`, `mapError`, `andThen`, `orElse` with C++20 concepts and correct value categories; verified transform, propagation and callback-return constraints in tests.
- [x] 2.4 Implement `Expected<void, ErrorT>` with success/error states, `error()`, `value()` and void monadic operations; verified default success, error construction and callbacks.
- [x] 2.5 Enforce exception-free contract: no throw expressions, all operations noexcept, `-fno-exceptions` on the expected target, precondition violations call `std::terminate`; verified by build and noexcept static_asserts.

## 3. Tests, naming and docs

- [x] 3.1 Complete `libs/expected/tests/expectedTests.cpp` covering state, access, `Unexpected`, void specialization, monadic operations, compile-time `requires` and noexcept checks; verified `ctest --test-dir build --output-on-failure` passes.
- [x] 3.2 Document API and limits in `libs/expected/README.md`; update root README/libs README from "no libraries yet" to `expected`; verified links and commands.
- [x] 3.3 Add `readability-identifier-naming` CheckOptions to `.clang-tidy`, rename all project identifiers from snake_case to camelCase (functions/variables) and CamelCase (types); verified clang-tidy reports no warnings. Also renamed all template parameters to meaningful ValueT/ErrorT-style names and switched logical !, &&, || to not/and/or; re-ran tests and lint.
- [x] 3.4 Record MR-only workflow, naming and no-exceptions rules in `AGENTS.md`; ensured the working branch is `add-expected` (never commit to main).

## 4. Verification

- [x] 4.1 Run the full clang64 check set: configure with compile commands, build, ctest, clang-format dry run, clang-tidy, `python runCppcheck.py --build-dir build`, and `openspec validate --all`; fix findings.
- [x] 4.2 Review `git diff` against the spec and design, confirm only intended files changed, commit on `add-expected`, push it, open a PR for user review (do not merge).

## 5. Review fixes and CMake layout

- [x] 5.1 Fix rvalue-qualified `operator*` (both overloads) to move from storage after the precondition check; add rvalue operator* regression tests.
- [x] 5.2 Remove the excessive `ExpectedErrorConstructible` requirement from all four `Expected<void, ErrorT>::orElse` overloads; add an error-type-changing void orElse test.
- [x] 5.3 Make `map`/`mapError` accept reference-returning callbacks by decaying the callback result; strengthen result constraints with constructibility checks and add compile-time coverage.
- [x] 5.4 Make `Expected<void, ErrorT>::operator*` enforce its precondition; fix the errorOr fallback template-parameter name and the remaining template-placeholder mention in README.
- [x] 5.5 Move `cpp_utils_declare_library(expected)` into the root `CMakeLists.txt`, remove `cmake/libraries.cmake`, and use camelCase for project CMake files (`cppUtils.cmake`, `cppUtilsConfig.cmake.in`) and keep CMake package install filenames `cpp_utils-*` by convention; verify install + find_package.
- [x] 5.6 Record the spec -> test -> code workflow explicitly in AGENTS.md, OpenSpec config and README.
- [x] 5.7 Re-run the full check set, commit and push to PR #1, then request a subagent re-review.

## 6. Re-review fixes

- [x] 6.1 Make the result constructibility check reference-only (`ExpectedResultConstructible`), so prvalue `Expected<Immobile, int>` works for andThen/orElse; pass raw `invoke_result_t` to void orElse constraints; split `MappedValue` (value-result exclusions) from `MappedError` (any constructible error result, including tags) and add regression tests/concepts.
- [x] 6.2 Re-run full checks, commit and push to PR #1, request subagent re-review.
- [x] 6.3 Fix the review-found `mapError` tag-result regression by splitting `MappedValue`/`MappedError`; add tests for tag-valued mapError results.
