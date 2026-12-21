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

- [x] 4.1 Replace the visitor-centered internals with `fields(body)` returning `std::tuple` of field references and derive `fieldsCount`, `FieldsTuple`, `FieldType` and `getField` from it; keep `forEachField` as a thin index traversal.
- [x] 4.2 Use PFR-like binary-search count probing with a linear fallback for non-value-initializable aggregates; keep the shape gates and the 64-field limit.
- [x] 4.3 Generate the 65 `fieldsImpl` overloads with internal `__VA_OPT__` macros instead of hand-written visitor overloads.
- [x] 4.4 Migrate tests and docs, add tuple view/FieldsTuple/boundary/fallback assertions, and run build, ctest, clang-format, clang-tidy, cppcheck and `openspec validate --all --strict`.
