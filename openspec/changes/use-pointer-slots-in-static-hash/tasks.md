# Tasks

## 1. Implementation

- [x] 1.1 Replace PHF bool slot with `{KeyT key; const ValueT* value}` pointing to `Entries`; support key 0; remove positivity/sentinel checks.
- [x] 1.2 Add pointer-Swiss fallback without `control` for N ≤ 64 budget exhaustion; keep control-Swiss for N > 64.
- [x] 1.3 Remove `elementAt` helper and use direct pointer access; add `NonCopyableTable` base and apply to all table types.
- [x] 1.4 Update tests: zero-key and fallback coverage, noncopyable/nonmovable static_asserts; keep compile-fail cases passing.

## 2. Verification

- [x] 2.1 Run full configure/build, all ctest targets, clang-format, clang-tidy `--warnings-as-errors=*`, cppcheck and `openspec validate --all --strict`.
- [x] 2.2 Update README/design; archive this change and validate.
- [ ] 2.3 Commit and push pointer-slot follow-up to PR #3; wait for GitHub Actions.
- [ ] 2.4 Attempt Orbit Profiler at D:\Desktop\ORBIT_PROFILER_1.0.2 on the lookup benchmark; record whether profiling was possible and any findings.
