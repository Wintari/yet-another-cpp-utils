# Tasks

## 1. Tests first

- [x] 1.1 Update `libs/staticHash/tests/staticHashTests.cpp`: cover key `0` for singleton, PHF and Swiss tables (present -> pointer, absent -> `nullptr`), and keep the `{2,3,4}` empty-slot zero regression meaningful with `occupied`.
- [x] 1.2 Remove `tests/compileFail/zeroKey.cpp` and its CMake expectation mapping; add a duplicate-zero compile-fail case (or extend duplicate test) and verify duplicate zero is still rejected.
- [x] 1.3 Verify the updated tests fail against the current sentinel-based header (zero key is rejected) before changing it.

## 2. Implementation and documentation

- [x] 2.1 Add `bool occupied` to `PerfectMap::Slot`; set it on insert; check it in `find`; remove the `key == 0` guard and the positive-key checks from `makeMap`. Keep the Swiss `control` array. Verify all tests pass.
- [x] 2.2 Update `libs/staticHash/README.md` (unsigned keys include 0; PHF uses per-slot bool; Swiss keeps control; memory note) and any root docs that still say positive keys. Verify docs match tests and grep finds no stale zero-sentinel wording.
- [x] 2.3 Update `openspec/specs/static-hash/spec.md` via this delta on archive; confirm purpose and requirement say zero is valid and `zeroKey` compile-fail is gone.

## 3. Verification and delivery

- [x] 3.1 Run full configure/build, all ctest targets, clang-format, clang-tidy with warnings-as-errors, cppcheck and `openspec validate --all --strict`; verify maxKeys=64 smoke and install consumer still work.
- [x] 3.2 Commit the follow-up on `add-static-hash`, push to PR #3, wait for GitHub Actions (openspec/cpp/lint) to pass, then archive this change and push the archive commit.
