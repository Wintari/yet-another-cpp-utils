# Tasks

## 1. Tests first

- [x] 1.1 Add `libs/reflect/tests/reflect_tests.cpp` covering fieldsCount, FieldType, fields, getField (lvalue/const/rvalue), forEachField order, empty aggregate, 64-field aggregate and noexcept; verify the new target fails to compile with missing `yautils/reflect.hpp` before implementation.
- [x] 1.2 Add `libs/reflect/CMakeLists.txt` (`cpp_utils_library`, `-fno-exceptions`, `cpp_utils_add_test`, `cpp_utils_install`) and `cpp_utils_declare_library(reflect)` in the root `CMakeLists.txt`; verify configure reports the reflect test target.

## 2. Implementation and docs

- [x] 2.1 Implement `libs/reflect/include/yautils/reflect.hpp` with the public `fieldsCount`, `FieldType`, `fields`, `getField`, `forEachField` API and detail aggregate-count/structured-binding helpers; verify the reflect tests compile and `ctest` passes.
- [x] 2.2 Add `libs/reflect/README.md` and update root/README/AGENTS references if needed; verify documented API matches tests and links resolve.

## 3. Verification

- [x] 3.1 Run full checks: configure, build, ctest, clang-format dry-run on reflect files, clang-tidy, cppcheck and `openspec validate --all --strict`; fix findings.
- [x] 3.2 Review `git diff` for spec/test/code order and scope; confirm no unintended files changed.

## 4. Tuple-centered redesign (review follow-up)

- [x] 4.1 Replace the visitor-centered internals with `fields(body)` returning `std::tuple` of field references; add `FieldsTuple`, `FieldType` and `getField`, derive `fieldsCount` from independent probing, and keep `forEachField` as a thin index traversal.
- [x] 4.2 Use PFR-like binary-search count probing with a linear fallback for non-value-initializable aggregates; keep the shape gates and the 64-field limit.
- [x] 4.3 Generate the 65 `fieldsImpl` overloads with internal `__VA_OPT__` FOR_EACH macros instead of hand-written visitor overloads.
- [x] 4.4 Migrate tests and docs, add tuple view/FieldsTuple/boundary/fallback assertions, and run build, ctest, clang-format, clang-tidy, cppcheck and `openspec validate --all --strict`.

## 5. Tuple redesign review follow-up

- [x] 5.1 Diagnose a non-empty aggregate whose count probes to zero (require `std::is_empty_v`) and add the `unprobeable_nonempty` compile-fail case.
- [x] 5.2 Add compile-fail coverage for `fields`/`FieldsTuple`/`getField` on unsupported shapes and for the >64 fallback path; add `noexcept(fields(...))` coverage.
- [x] 5.3 Fix stale task wording, document the zero-count guard and rerun the full checks.

## 6. cppcheck upgrade and compact macros

- [x] 6.1 Pin cppcheck 2.23.0 in lint CI (build from the tagged source) and drop obsolete cppcheck 2.13 test suppressions.
- [x] 6.2 Restore the compact `__VA_OPT__` + `PARENS`/`EXPAND` FOR_EACH macro block; remove per-arity `FORWARD_N` macros and update design prose.
