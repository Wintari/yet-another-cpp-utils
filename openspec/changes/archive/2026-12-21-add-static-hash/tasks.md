# Tasks

## 1. Scaffold and contract tests

- [x] 1.1 Add `libs/staticHash/CMakeLists.txt` (`cpp_utils_library`, `-fno-exceptions -fno-rtti`, `cpp_utils_add_test`, `cpp_utils_install`) and `cpp_utils_declare_library(staticHash)` in the root `CMakeLists.txt`; verify configure exposes the staticHash test target.
- [x] 1.2 Add compile-time/runtime tests for the public contract: `makeMap<entries>()` in `static_assert`, present/absent `find`, N=0/N=1, several unsigned key widths, values, `noexcept`, and `constexpr`; verify the tests fail before the header is implemented.
- [x] 1.3 Add compile-fail cases for duplicate keys, zero key, `bool`/signed/string key, unsupported value, and N > `maxKeys`; verify they fail with the expected static_assert diagnostics.

## 2. Public API and validation

- [x] 2.1 Implement `libs/staticHash/include/yautils/staticHash.hpp` with `maxKeys`, key/value constraints, `makeMap<Entries>()`, and `find` returning `ValueT const*`; verify the N=0/N=1 and basic lookup tests pass.
- [x] 2.2 Implement duplicate detection, unsupported-type diagnostics and `N <= maxKeys` checks; verify all compile-fail cases in 1.3 pass with messages that name the violated requirement.
- [x] 2.3 Add the CMake cache option `CPP_UTILS_STATIC_HASH_MAX_KEYS` (default 1024) as a consumer-visible definition and expose `inline constexpr std::size_t maxKeys`; verify default and custom-limit builds. Automated `cpp_utils_staticHash_customLimit64` ctest verifies acceptance at 64 entries and diagnostic at 65.

## 3. PHF fast path

- [x] 3.1 Implement `B = bit_ceil(N)` capacity tiers, plain multiply-shift seed search with deterministic SplitMix64 multipliers, and the N-dependent start/budget cascade from design.md; verify tests observe PHF lookup results for small N.
- [x] 3.2 Add tests covering both a successful PHF build and an exhausted-budget path that advances to the next tier; verify the final table still returns correct values and misses.
- [x] 3.3 Verify the chosen attempt budgets against the compiler constexpr budget; add a target-level `-fconstexpr-steps` for Clang (and document GCC) if needed, verifying the default test build on Clang; the GCC toolchain was unavailable locally, so the GCC run was not performed (documented in design/README).

## 4. Uncapped Swiss fallback

- [x] 4.1 Implement the SoA Swiss table (`control`, `keys`, `values`) with `4B` capacity, multiplicative top-bit hash and uncapped linear probing; verify all keys for N in (64, 1024] are found and absent keys return `nullptr`.
- [x] 4.2 Add fallback-path tests: an adversarial key set with long probe chains still compiles and remains correct; a forced PHF-exhaustion case uses Swiss; duplicates remain rejected.
- [x] 4.3 Confirm the final fallback cannot report no-layout for any valid distinct key set with N <= `maxKeys`; verify by construction (empty slot exists at M>N) and by the tests.

## 5. Documentation and calibration

- [x] 5.1 Add `libs/staticHash/README.md` with API, capacity cascade, uncapped fallback, `maxKeys`, compile-time limits and usage example; update root README/libs docs and verify links and commands are accurate.
- [x] 5.2 Run a small benchmark/probe for PHF-success rates and lookup latency/memory at N=64/256/1024, record the results or calibration notes, and adjust internal budgets only if the outcome still meets the spec and design.

## 6. Integration verification

- [x] 6.1 Run configure, build, ctest, clang-format dry-run, clang-tidy, cppcheck and `openspec validate --all --strict`; verify the installed consumer can use `cpp_utils::staticHash` and its compile definition.
- [x] 6.2 Review `git diff` for scope and spec → test → code order; confirm no existing expected/reflect API or unrelated files changed.

## Workflow follow-up

- Archive the change and update the main spec after user review and PR approval.
- Verify the archived spec and final project checks.
