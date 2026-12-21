# Tasks

## 1. Tests first

- [x] 1.1 Add `libs/reflect/tests/reflectTests.cpp` covering fieldsCount, FieldType, fields, getField (lvalue/const/rvalue), forEachField order, empty aggregate, maxFields-default aggregate and noexcept; verify the new target fails to compile with missing `yautils/reflect.hpp` before implementation.
- [x] 1.2 Add `libs/reflect/CMakeLists.txt` (`cpp_utils_library`, `-fno-exceptions`, `cpp_utils_add_test`, `cpp_utils_install`) and `cpp_utils_declare_library(reflect)` in the root `CMakeLists.txt`; verify configure reports the reflect test target.

## 2. Implementation and docs

- [x] 2.1 Implement `libs/reflect/include/yautils/reflect.hpp` with the public `fieldsCount`, `FieldType`, `fields`, `getField`, `forEachField` API and detail aggregate-count/structured-binding helpers; verify the reflect tests compile and `ctest` passes.
- [x] 2.2 Add `libs/reflect/README.md` and update root/README/AGENTS references if needed; verify documented API matches tests and links resolve.

## 3. Verification

- [x] 3.1 Run full checks: configure, build, ctest, clang-format dry-run on reflect files, clang-tidy, cppcheck and `openspec validate --all --strict`; fix findings.
- [x] 3.2 Review `git diff` for spec/test/code order and scope; confirm no unintended files changed.

## 4. Tuple-centered redesign (review follow-up)

- [x] 4.1 Replace the visitor-centered internals with `fields(body)` returning `std::tuple` of field references; add `FieldsTuple`, `FieldType` and `getField`, derive `fieldsCount` from independent probing, and keep `forEachField` as a convenience traversal (final shape: `std::apply` wrapper, see 8.5).
- [x] 4.2 Use PFR-like binary-search count probing with a linear fallback for non-value-initializable aggregates; keep the shape gates and the maxFields limit.
- [x] 4.3 Generate the `fieldsImpl` overloads instead of hand-writing visitor overloads (final implementation is CMake-generated, see 7.1).
- [x] 4.4 Migrate tests and docs, add tuple view/FieldsTuple/boundary/fallback assertions, and run build, ctest, clang-format, clang-tidy, cppcheck and `openspec validate --all --strict`.

## 5. Tuple redesign review follow-up

- [x] 5.1 Diagnose a non-empty aggregate whose count probes to zero (require `std::is_empty_v`) and add the `unprobeable_nonempty` compile-fail case.
- [x] 5.2 Add compile-fail coverage for `fields`/`FieldsTuple`/`getField` on unsupported shapes and for the >maxFields fallback path; add `noexcept(fields(...))` coverage.
- [x] 5.3 Fix stale task wording, document the zero-count guard and rerun the full checks.

## 6. cppcheck upgrade and compact macros

- [x] 6.1 Pin cppcheck 2.23.0 in lint CI (build from the tagged source) and drop obsolete cppcheck 2.13 test suppressions.
- [x] 6.2 Experiment with a compact `__VA_OPT__` FOR_EACH macro block; later superseded by configure-time CMake generation (7.1).

## 7. CMake generation, configurable limit, camelCase naming

- [x] 7.1 Add configure-time `libs/reflect/cmake/generateFields.cmake` producing `yautils/detail/reflectFields.hpp` for `0..maxFields`; add generated include path/install and remove the macro block.
- [x] 7.2 Add cache option `CPP_UTILS_REFLECT_MAX_FIELDS` (default 64), pass `YAUTILS_REFLECT_MAX_FIELDS` as a compile definition, expose `inline constexpr std::size_t maxFields`, then `#undef`; replace hardcoded 64 checks.
- [x] 7.3 Rename project-owned files/folders to camelCase and update CMake, CI, scripts, tests and docs; document exceptions for conventional/tool filenames.
- [x] 7.4 Validate default and custom maxFields=8 builds and installed consumers, generated header, ctest, format, clang-tidy, cppcheck and `openspec validate --all --strict`.
- [x] 7.5 Register the generator in `CMAKE_CONFIGURE_DEPENDS`, fix README custom-limit build example, correct camelCase/lowercase wording and document CMake package-name exceptions.

## 8. Code-review polish

- [x] 8.1 Remove duplicated `static_assert` + `if constexpr` guards: use top-level `static_assert`s and accept secondary compiler errors; drop redundant aggregate checks and guard branches from `fields`/`getField`/`forEachField`.
- [x] 8.2 Mark named index-sequence parameters `[[maybe_unused]]` instead of `static_cast<void>(indices)`; replace the inheritance tuple-array traits with a `fieldsTupleContainsArray` variable-template specialization. (The visitor-result void cast and fold were removed together with the index helper in 8.5.)
- [x] 8.3 Re-run build/ctest, format, clang-tidy, cppcheck and `openspec validate --all --strict` after the refactor.
- [x] 8.4 After review follow-up, restore simple top-level `static_assert`s instead of failure-branch assertions so invalid indices may also cause stdlib template errors.
- [x] 8.5 Make `forEachField(body, visitor)` a thin `std::apply` wrapper over `fields(body)` that returns the visitor result and passes field references; remove the index-sequence helper and rewrite tests/spec/design/README. Document the `maxFields + 1` value as an exclusive overflow sentinel.
- [x] 8.6 Add `forEachField` coverage for const/rvalue/volatile field categories and rvalue-only/lvalue-only/move-only visitors; fix the remaining `>64` wording.
- [x] 8.7 Restore the type-level index traversal under the distinct name `forEachFieldIndex<Body>(visitor)` (visitor by value/lvalue, `integral_constant` indices, void result) and cover it in tests/spec/design/README.
- [x] 8.8 Consolidate all reflect `detail` helpers into one namespace block.
- [x] 8.9 Make generated `reflectFields.hpp` self-contained (include guard, includes, namespace detail, forward declaration) and include it via `<yautils/detail/reflectFields.hpp>` at the very top of `reflect.hpp`.
- [x] 8.10 Remove the `checkedFieldsCount` wrapper: perform the aggregate/limit/fieldsAreSupported checks directly in public `fieldsCount<Body>()`, and let `fields()` call `fieldsCount()`. Keep only the algorithmic helpers needed for count probing.
- [x] 8.11 Final cosmetic cleanup: removed redundant `detail::` qualifiers inside `namespace detail`, folded single-use `FieldsBindable` into `fieldsAreSupported`, shortened the fallback comment. Kept named `[[maybe_unused]]` index-sequence parameters because clang-tidy `readability-named-parameter` requires names; shortened the forEachFieldIndexImpl one to `seq` so the signature fits one line.
