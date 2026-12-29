# Flow Ledger: `abseil/abseil-cpp` (`absl/strings/escaping.cc` Base64)

## Step 1 — Fork Setup, Policy Audit, Oracle Freeze & Baseline

### 1.1 Repository & Policy Audit (`2026-12-28`)
- **Upstream:** `abseil/abseil-cpp`, base branch `master`, HEAD commit `efcaa50a` ("Add missing SKIP_ABSL_INLINE_NAMESPACE_CHECK and fix formatting of all files").
- **Fork:** `offlineartisan/abseil-cpp`, local branch `rattle-opt` created off `upstream/master`.
- **Effective license:** Apache-2.0 at root (`LICENSE`) and on every touched/included file (`absl/strings/escaping.cc`, `absl/strings/escaping.h`, `absl/strings/escaping_test.cc`, `absl/strings/escaping_benchmark.cc`, `absl/strings/BUILD.bazel`, `absl/strings/CMakeLists.txt`, `absl/base/internal/cpu_detect.h`). Permissive — `rattle-opt` does not need to remain private for copyleft reasons.
- **AI policy (quoted):** No AI policy or AI restriction appears in `CONTRIBUTING.md`, `README.md`, `FAQ.md`, or `.github/`.
- **CLA requirement (quoted from `CONTRIBUTING.md:11-15`):** "Contributions to this project must be accompanied by a Contributor License Agreement... Head over to `https://cla.developers.google.com/` to see your current agreements on file or to sign a new one." (Human user intervention gate before upstream submission.)
- **Issue-first / go-ahead rule (quoted from `CONTRIBUTING.md:88-91`):** "For speculative changes, consider opening an Abseil issue and discussing it first. If you are suggesting a behavioral or API change, consider starting with an Abseil proposal template." (Not mandatory for a pure internal speedup preserving exact API & behavior.)
- **PR rules & template:**
  - `.github/PULL_REQUEST_TEMPLATE.md` reminds contributors to read `CONTRIBUTING.md` and notes Googlers must use Piper CLs.
  - `CONTRIBUTING.md:82-86`: small PRs narrowly focused on a single concern -> scoping strictly to Base64 (`Base64EscapeInternal` / `Base64UnescapeInternal`), leaving `HexStringToBytes` untouched for focus.
  - `CONTRIBUTING.md:96-99`: format modified lines with `git clang-format` (`.clang-format`: `BasedOnStyle: Google`).
- **Tests / checks required:** `absl_escaping_test` (`ctest` / `bazel test`), GCC + Clang warning flags (CI sets `-Werror` on Ubuntu GCC), C++17 minimum (CI tests C++17/20/23), Debug + Release, static + shared + monolithic-shared CMake link modes, ASan + UBSan.
- **Open & recent PRs touching `absl/strings/escaping.cc`:**
  - `#2732` (open): `Eliminate unsafe buffer usage in absl/strings escaping.` — migrates raw pointers to `string_view` / `BufferSpan`; zero SIMD/vectorization.
  - `#2690` (open): `Simplify absl/strings.` — does not modify `escaping.cc`.
  - No open or recently merged PRs optimize Base64 encode/decode.

### 1.2 Baseline Stack Usage & Object Size
- Command: `g++ -O3 -std=c++17 -I. -fstack-usage -c absl/strings/escaping.cc -o rattle_opt/build/escaping_base.o` (`g++ (GCC) 16.2.1 20260810`)
- `Base64EscapeInternal`: **32 B** static
- `Base64UnescapeInternal<std::string>`: **656 B** static (due to by-value lambda capture of `const std::array<signed char, 256>& unbase64` at `escaping.cc:996`!)
- `Base64Escape` / `WebSafeBase64Escape`: **48 B** static
- `Base64Unescape` / `WebSafeBase64Unescape`: **8 B** static
- `size escaping_base.o`: `text=27793, data=8, bss=0, dec=27801`

### 1.3 Baseline Unit Tests (`absl_escaping_test`)
- CMake configure: `cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_STANDARD=17 -DABSL_BUILD_TESTING=ON -DABSL_USE_EXTERNAL_GOOGLETEST=ON -DABSL_FIND_GOOGLETEST=ON`
- Build: `cmake --build build --target absl_escaping_test -j2`
- Result: **28/28 tests PASSED** (1 pre-existing `DISABLED_HugeData`).

### 1.4 Frozen Upstream Oracle & Independent Python Reference
- Harness: `rattle_opt/c_harness/oracle_bench.cc` compiled with `g++ -O3 -std=c++17`, covering 311 deterministic lengths (`0..300`, `511..513`, `1023..1025`, `4095..4097`, `65536`), all 256 single bytes + all 65,536 byte pairs, 24,576 single-byte mutations across a 96-char encoded block, MIME `\r\n` 76-char line-wrapped decode, dot-padding, whitespace, and non-canonical trailing bits.
- Frozen SHA-256 digests (unmodified upstream `efcaa50a`):
  - `SHA256_STD_ENC = 8e1b982afac2369d2a714ab53296cdff07eb7c15101a54d82b6ded2077479777`
  - `SHA256_WEB_ENC = 0598a34792a9e64af3a7a415a169779e9e2014475496190133967490d33ccf91`
  - `SHA256_STD_DEC = 6f62335cafe93f004518f71c31550ec76d634d86b200370f6841bda76412f496`
  - `SHA256_WEB_DEC = 6f62335cafe93f004518f71c31550ec76d634d86b200370f6841bda76412f496`
  - `SHA256_EDGE    = 998efa5c25faa486cae436fa0188080d17e6b5d160d71e9415aee0cbe54e6aa2`
- **Independent Python 3 `base64` RFC 4648 reference:**
  - `PY_SHA256_STD_ENC = 8e1b982afac2369d2a714ab53296cdff07eb7c15101a54d82b6ded2077479777` (**EXACT MATCH**)
  - `PY_SHA256_WEB_ENC = 0598a34792a9e64af3a7a415a169779e9e2014475496190133967490d33ccf91` (**EXACT MATCH**)
  - `PY_SHA256_STD_DEC = 6f62335cafe93f004518f71c31550ec76d634d86b200370f6841bda76412f496` (**EXACT MATCH**)
  - `PY_SHA256_WEB_DEC = 6f62335cafe93f004518f71c31550ec76d634d86b200370f6841bda76412f496` (**EXACT MATCH**)

### 1.5 Unmodified Shipped Baseline Benchmarks
- Machine: AMD Ryzen 9 7900X3D (x86-64 Linux), pinned `taskset -c 4`, 31 rounds median after warmup.
- Compiler & flags: `g++ (GCC) 16.2.1`, `-O3 -std=c++17` (default baseline x86-64 ISA, CMake Release).

| Workload | `std_enc` (ns / GB/s) | `web_enc` (ns / GB/s) | `std_dec` (ns / GB/s) | `web_dec` (ns / GB/s) |
|---|---:|---:|---:|---:|
| 16 B raw | 34.6 ns (0.46) | 34.2 ns (0.47) | 42.0 ns (0.57) | 35.3 ns (0.62) |
| 64 B raw | 58.8 ns (1.09) | 61.4 ns (1.04) | 89.5 ns (0.98) | 83.2 ns (1.03) |
| 256 B raw | 163.3 ns (1.57) | 164.1 ns (1.56) | 267.9 ns (1.28) | 265.6 ns (1.29) |
| 1024 B raw | 625.5 ns (1.64) | 644.4 ns (1.59) | 1319.9 ns (1.04) | 1390.5 ns (0.98) |
| 4096 B raw | 3768.9 ns (1.09) | 3647.4 ns (1.12) | 5404.1 ns (1.01) | 4191.9 ns (1.30) |
| 16384 B raw | 9755.8 ns (1.68) | 9664.4 ns (1.70) | 16563.8 ns (1.32) | 16736.8 ns (1.31) |
| 65536 B raw | 50861.7 ns (1.29) | 57610.4 ns (1.14) | 100005.6 ns (0.87) | 89144.0 ns (0.98) |
| `real_bm_websafe` (15370 B raw / 20494 B b64) | — | 12891.6 ns (1.19) | — | 22442.8 ns (0.91) |
| `real_mime_76` (22424 B b64 w/ `\r\n`) | — | — | 26013.7 ns (0.86) | — |

### 1.6 `jev_proof_match.py` Check
- Command: `python3 /home/offlineartisan/rattle/docs/dsp/tools/jev_proof_match.py match absl/strings/escaping.cc --source "abseil-cpp, C++17, -O3"`
- Outcome: errored (`failed to locate body for pub fn load_f64x4 in /home/offlineartisan/rattle/proofs/dsp_core/src/lib.rt`). Inspected `@rattle_dsp_proofs//dsp_core` directly per `rattlecage` Step 2.2: `specs/SwarCodec.antt` and `lemmas/SwarCodec.antt` provide `b64_val_spec`, `b64_needed_chars`, `b64_all_valid`, `b64_out_byte_spec`, `b64_all_valid_false_of`, `b64_all_valid_step`, `b64_all_valid_step_at`, `bit7_val`, `b64_or_invalid4_exact`, `b64_pack0`, `b64_pack1`, `b64_pack2`.

---

## Step 2 & 3 — Rattle Proofs & Direct Native FFI (in progress)
