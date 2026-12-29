# Target Sheet: `abseil/abseil-cpp` (`absl/strings/escaping.cc` Base64)

## 1. Repository & Upstream Policy

- **Upstream URL:** `https://github.com/abseil/abseil-cpp`
- **Fork URL:** `https://github.com/offlineartisan/abseil-cpp`
- **Base branch:** `master` (verified at commit `efcaa50a`, 2026-12-28)
- **Root license:** Apache-2.0 (`LICENSE`, permissive — no copyleft restriction).
- **Per-file licenses of touched / included files:**
  - `absl/strings/escaping.cc`: Apache-2.0 (lines 1–13)
  - `absl/strings/escaping.h`: Apache-2.0 (lines 1–14)
  - `absl/strings/escaping_test.cc`: Apache-2.0 (lines 1–13)
  - `absl/strings/escaping_benchmark.cc`: Apache-2.0 (lines 1–13)
  - `absl/strings/BUILD.bazel`, `absl/strings/CMakeLists.txt`: Apache-2.0 (lines 1–15)
  - `absl/base/internal/cpu_detect.h`: Apache-2.0 (lines 1–13)
  - `rattle-opt` branch privacy: permissive repo, no copyleft restriction.
- **CLA / DCO:** Google Contributor License Agreement required (`https://cla.developers.google.com/`, quoted in `CONTRIBUTING.md:9-19`). Note: human user must confirm Google CLA before upstream PR submission.
- **AI policy:** None stated in `CONTRIBUTING.md`, `README.md`, `FAQ.md`, or `.github/` (no AI ban). Exact AI disclosure still mandatory per `rattlecage-pr`.
- **Issue-first / Go-ahead rule:** `CONTRIBUTING.md:88-91` says: "For speculative changes, consider opening an Abseil issue and discussing it first. If you are suggesting a behavioral or API change, consider starting with an Abseil proposal template." (Advisory for speculative / API changes; this is a pure internal performance optimization preserving exact existing API and behavior.)
- **PR scoping & formatting:**
  - `CONTRIBUTING.md:82-86`: "Create **small PRs** that are narrowly focused on **addressing a single concern**."
  - `CONTRIBUTING.md:68-74, 96-99`: Google C++ Style Guide; `.clang-format` uses `BasedOnStyle: Google`; format only modified lines (`git clang-format`).
  - PR template (`.github/PULL_REQUEST_TEMPLATE.md`): short reminder of `CONTRIBUTING.md` and Googler Piper CL note.
- **Compiler warning gates (from `absl/copts/GENERATED_AbseilCopts.cmake` and `.github/workflows/cmake.yml`):**
  - GCC: `-Wall -Wextra -Wcast-qual -Wconversion-null -Wformat-security -Wmissing-declarations -Wnon-virtual-dtor -Woverlength-strings -Wpointer-arith -Wundef -Wunused-local-typedefs -Wunused-result -Wvarargs -Wvla -Wwrite-strings -DNOMINMAX` (+ `-Werror` in Ubuntu CI).
  - Clang: `-Wall -Wmost -Wextra -Wc++98-compat-extra-semi -Wcast-qual -Wconversion -Wdeprecated-pragma -Wfor-loop-analysis -Wformat-security -Wgnu-redeclared-enum -Winfinite-recursion -Winvalid-constexpr -Wliteral-conversion -Wmissing-declarations -Wnullability-completeness -Woverlength-strings -Wpointer-arith -Wself-assign -Wshadow-all -Wshorten-64-to-32 -Wsign-conversion -Wstring-conversion -Wtautological-overlap-compare -Wtautological-unsigned-zero-compare -Wthread-safety -Wundef -Wuninitialized -Wunreachable-code -Wunused-comparison -Wunused-local-typedefs -Wunused-result -Wvla -Wwrite-strings -DNOMINMAX`.
  - Minimum C++ standard: C++17 (`-std=c++17`, CI tests `c++17`, `c++20`, `c++23`).
- **Coding conventions (from `absl/strings/escaping.cc` and `absl/random/internal/chacha_impl.cc`):**
  - `absl::base_internal::GetCpuFeatures()` in `absl/base/internal/cpu_detect.h` (`//absl/base:cpu_detect` / `absl::base_cpu_detect`), already visible to `//absl:__subpackages__` and already included in `CMake/AbseilDll.cmake`.
  - Per-function x86 ISA target attributes `__attribute__((target("ssse3")))` and `__attribute__((target("avx2")))` on GCC/Clang when `__SSSE3__`/`__AVX2__` are not globally enabled, plus MSVC `_MSC_VER` compile-time guards, and lock-free `ABSL_CONST_INIT std::atomic<FnPtr>` dispatch (matching `absl/random/internal/chacha_impl.cc`).
  - ARM64 little-endian NEON guarded by `defined(ABSL_INTERNAL_CPU_DETECT_ARM) && defined(ABSL_IS_LITTLE_ENDIAN) && (((defined(__aarch64__) || defined(__arm64__)) && defined(__ARM_NEON)) || (defined(_MSC_VER) && !defined(__clang__) && defined(_M_ARM64)))` (or `ABSL_INTERNAL_HAVE_ARM_NEON`).
  - Exclude CUDA device mode (`!defined(__CUDA_ARCH__)`) and Windows ARM64EC (`!defined(_M_ARM64EC) && !defined(__arm64ec__)`).
  - Use `absl_nonnull` / `absl_nullable` nullability annotations on pointer params where Clang `-Wnullability-completeness` applies, `ABSL_PREDICT_FALSE`, `ABSL_CONST_INIT`, `absl::big_endian::Load32` / `Load16`.
  - No `unsafe` / UB pointer arithmetic out of bounds; clean under `-fsanitize=address,undefined`.
- **Work in flight (checked 2026-12-28 via `gh api`):**
  - Open PR `#2732` (`Eliminate unsafe buffer usage in absl/strings escaping.`): migrates raw pointers in `escaping.cc` to `string_view` / `BufferSpan`, no SIMD/vectorization.
  - Open PR `#2690` (`Simplify absl/strings.`): touches `string_view.h` / `str_cat.h`, does not touch `escaping.cc`.
  - Zero open or recently merged PRs vectorize `Base64EscapeInternal` or `Base64UnescapeInternal`.

## 2. Intended Execution Environments & Build Matrix

| Target / Preset | Hot-Path Backend | Compiler / Arch | Default FP Contraction | Stack Constraints | Verification Method |
|---|---|---|---|---|---|
| Linux x86-64 default Release (`-O3`, baseline SSE2 ISA) | Runtime-dispatched AVX2 (24→32 enc / 32→24 dec), fallback SSSE3 (12→16 / 16→12), fallback scalar | GCC 16.2.1 & Clang 23.1.5 / x86-64 (Ryzen 9 7900X3D) | N/A (integer-only Regime A) | Low (baseline `Base64EscapeInternal` = 32 B, `Base64UnescapeInternal` = 656 B due to by-value lambda capture) | **Run natively** (unit tests, ASan+UBSan, pinned benchmarks on `taskset -c 4`, forced scalar/SSSE3/AVX2 paths) |
| Linux x86-64 `-march=native` / `-mavx2` / `-mssse3` | Compile-time AVX2 or SSSE3 directly | GCC 16.2.1 & Clang 23.1.5 / x86-64 | N/A (Regime A) | Same | **Run natively** |
| Linux x86-64 Debug + ASan + UBSan | Runtime-dispatched AVX2/SSSE3 + scalar | GCC 16.2.1 & Clang 23.1.5 / x86-64 | N/A (Regime A) | Same | **Run natively** |
| Linux x86-64 Shared / Monolithic DLL CMake modes | Same (`abseil_dll` / shared libs) | GCC 16.2.1 / x86-64 | N/A (Regime A) | Same | **Run natively** |
| Linux AArch64 little-endian | AArch64 NEON (`vld3q_u8`/`vst4q_u8`/`vqtbl4q_u8` 48→64 enc, `vld4q_u8`/`vst3q_u8`/`vqtbl1q_u8` 64→48 dec) + scalar tail | `zig c++ -target aarch64-linux-musl -O3` | N/A (Regime A) | Same | **Run emulated** under `qemu-aarch64-static` (correctness/parity only; zero ARM speed claims) |
| WASM32 / big-endian / RISC-V / non-SIMD x86 | Portable scalar path | `zig c++ -target wasm32-wasi` (or scalar-forced x86-64 build) | N/A (Regime A) | Same | **Compiled only** (WASM) / **Run natively** (scalar path forced on x86-64) |
| Apple Silicon macOS / Windows MSVC | NEON (Apple Silicon) / SSSE3 or AVX2 (MSVC) | Apple Clang / MSVC | N/A (Regime A) | Same | **Not tested** (no linked macOS/Windows runner used in this sub-agent run) |

## 3. Configuration Options

| Option / Macro | Default | Effect on output | Effect on speed or memory | Upstream tests that build it |
|---|---|---|---|---|
| `CMAKE_BUILD_TYPE` (`Release` / `Debug`) | `Release` for shipped perf | Identical (exact integer codec) | `-O3` vs `-Og`; `ABSL_ASSERT` / `assert` active in Debug | CI tests both `Debug` and `Release` |
| `BUILD_SHARED_LIBS` / `ABSL_BUILD_MONOLITHIC_SHARED_LIBS` | `OFF` / `OFF` | Identical | Shared/monolithic DLL linkage (`CMake/AbseilDll.cmake`) | CI tests `static`, `shared`, `monolithic-shared` |
| `CMAKE_CXX_STANDARD` (`17`, `20`, `23`) | `17` | Identical | Minimal | CI tests `c++17`, `c++20`, `c++23` |
| `__AVX2__` / `__SSSE3__` / `__ARM_NEON` | Baseline x86-64 has SSE2 only; ARM64 has NEON | Identical (exact integer codec) | Enables compile-time vs runtime-dispatched SIMD paths | Default builds have baseline ISA; `-march=native` builds enable compile-time SIMD |
| `Base64Escape` vs `WebSafeBase64Escape` | Standard (`+/`, padded `=`) vs WebSafe (`-_`, unpadded) | Different 62/63 chars & padding | Both route through `Base64EscapeInternal` | `absl_escaping_test` tests both |
| `Base64Unescape` vs `WebSafeBase64Unescape` | Standard (`+/`) vs WebSafe (`-_`), whitespace skipping, optional `=` / `.` padding | Different 62/63 decode mapping | Both route through `Base64UnescapeInternal` | `absl_escaping_test` tests both |

## 4. Shipped-Build Impact Truth Table

| Function / Entrypoint | Shipped builds executing modified code | Targets bypassed |
|---|---|---|
| `absl::Base64Escape` (`escaping.cc:1133`) | **100%** of shipped builds (calls `Base64EscapeToStringInternal` → `Base64EscapeInternal`) | None |
| `absl::WebSafeBase64Escape` (`escaping.cc:1139`) | **100%** of shipped builds (calls `Base64EscapeToStringInternal` → `Base64EscapeInternal`) | None |
| `absl::Base64Unescape` (`escaping.cc:1124`) | **100%** of shipped builds (calls `Base64UnescapeInternal`) | None |
| `absl::WebSafeBase64Unescape` (`escaping.cc:1128`) | **100%** of shipped builds (calls `Base64UnescapeInternal`) | None |

Note: Because default Linux/macOS/Windows x86-64 builds compile without `-mavx2` or `-mssse3`, **runtime CPU dispatch** via `absl::base_internal::GetCpuFeatures()` + per-function `__attribute__((target("avx2")))` / `__attribute__((target("ssse3")))` is essential so default shipped binaries get full AVX2/SSSE3 speedups without requiring `-march=native`.

## 5. Numerical & Cross-Backend API Contract

- **Regime A (Exact integer / byte-for-byte codec, 0 LSB drift):**
  - Encode: RFC 4648 §4 (`kBase64Chars`, `do_padding = true`) and RFC 4648 §5 (`kWebSafeBase64Chars`, `do_padding = false`). Output bytes and length must be bit-for-bit identical to both unmodified upstream and Python's `base64` RFC 4648 reference across all inputs.
  - Decode: RFC 4648 §4 (`kUnBase64`) and §5 (`kUnWebSafeBase64`), **plus Abseil's documented extensions**:
    1. Arbitrary ASCII whitespace (`absl::ascii_isspace`: `' '`, `'\t'`, `'\n'`, `'\v'`, `'\f'`, `'\r'`) skipped anywhere in input.
    2. Optional padding (0 pad chars accepted even when `state == 2` or `state == 3`).
    3. Both `'='` and `'.'` accepted interchangeably as pad characters (and mixed, e.g., `"YQ=."`).
    4. Non-zero trailing bits in the final 2- or 3-character quantum are silently ignored (truncated via `>> 4` or `>> 2`), matching upstream's exact behavior.
    5. Return `false` and clear `*dest` on any invalid character, `state == 1`, or mismatched pad count (`equals != 0 && equals != expected_equals`).
    6. Never read outside `[src, src + szsrc)` and never write outside `[dest, dest + szdest)`.
- **Two references:**
  1. **Previous implementation (compatibility oracle):** Unmodified `abseil-cpp` commit `efcaa50a` compiled with GCC 16.2.1 `-O3 -std=c++17`.
  2. **Independent reference (accuracy):** Python 3 `base64.b64encode` / `base64.urlsafe_b64encode` / `base64.b64decode` / `base64.urlsafe_b64decode` on strict RFC 4648 inputs, plus independent scalar RFC 4648 + Abseil-extension checker for whitespace and `'.'` padding cases.

## 6. Stack Frame Budget

Measured baseline (`g++ -O3 -std=c++17 -I. -fstack-usage -c absl/strings/escaping.cc`):
- `Base64EscapeInternal`: **32 B** static
- `Base64UnescapeInternal<std::string>`: **656 B** static (notably bloated because lambda at line 996 captures `unbase64` (`std::array<signed char, 256>`) by value instead of by reference!)
- `Base64Escape` / `WebSafeBase64Escape`: **48 B** static
- `Base64Unescape` / `WebSafeBase64Unescape`: **8 B** static
- Budget target: keep all Base64 frames `<= 512 B` (hard fail > 4 KB / growth > 32 KB, warn > 8 KB). Fixing the by-value `unbase64` capture will *reduce* stack usage below baseline!

## 7. Role of Rattle on Each Target

- **x86-64 Linux (`rattle_opt/` on branch `rattle-opt`):** Proved Rattle kernels (`#![total]`, `proved = True`, 0 axioms) reusing `@rattle_dsp_proofs//dsp_core` `SwarCodec` RFC 4648 Base64 specifications & lemmas, exported via `libabseil_b64_rattle.so` and verified via direct C++ FFI parity & benchmark harness.
- **Native C++ backport (clean topic branch `perf/simd-base64`):** Idiomatic C++17 implementation in `absl/strings/escaping.cc` with zero Rattle dependencies. Rattle proofs cover the x86-64 Linux Rattle kernels only, never the C++ patch.
