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

## Step 2 & 3 — Proved Rattle Kernels (`base/` & `opt/`) & Direct Native FFI

### 2.1 Crate Structure & `dsp_core` Reuse
- `rattle_opt/base/` (`abseil_b64_base`): `#![total]`, `#![targets("x86_64-linux")]` scalar RFC 4648 §4 (standard) and §5 (web-safe) block encode/decode kernels (`b64_encode_blocks_base`, `b64_encode_web_blocks_base`, `b64_decode_blocks_base`, `b64_decode_web_blocks_base`), reusing `@rattle_dsp_proofs//dsp_core` (`SwarCodec` specs/lemmas + `IntSimdLanes` `check_list_from`, `check_list_from_sound`, `get_elem_to_get_or`, `get_or_set_step`).
- `rattle_opt/opt/` (`abseil_b64_opt`): `#![total]`, `#![targets("x86_64-linux")]` Muła-Lemire 128-bit SIMD (`u8x16` + `u32x4` via `ToBytes` zero-cost transmute, eliminating scalarized variable byte shifts) encode/decode kernels (`b64_encode_blocks_opt`, `b64_encode_web_blocks_opt`, `b64_decode_blocks_opt`, `b64_decode_web_blocks_opt`) reusing `dsp_core::{load_u8x16, store_u8x16}`, `SwarCodec`, `IntSimdLanes`, and `SimdLanes`, plus `opt/proofs/MulaLemire.antt` (exhaustive reflective proof over all 64 encode inputs and all 256 decode inputs for both RFC 4648 §4 and §5, plus `HasBytes 4 4` word/byte extraction lemmas).
- `rattle_opt/src/lib.rt` (`abseil_b64_bridge` -> `libabseil_b64_rattle.so`): thin `#[unsafe(no_mangle)] pub extern "C"` FFI wrapper exposing all 8 functions (`abseil_b64_{encode,decode}{,_web}_blocks_{base,opt}`).

### 2.2 Proof Verdict, Axiom Audit, `dup_scan`, Planted-Bug Check, and `objdump` Audit
- Command:
  ```bash
  (cd rattle_opt && bazel test --jobs=2 --local_resources=memory=2048 \
    --disk_cache="$HOME/.cache/rattle-bazel-disk-cache" --nocache_test_results \
    @rattle_dsp_proofs//dsp_core:dsp_core_test //base:abseil_b64_base_test //opt:abseil_b64_opt_test \
    && bazel build --jobs=2 --local_resources=memory=2048 \
    --disk_cache="$HOME/.cache/rattle-bazel-disk-cache" //:abseil_b64_bridge //:libabseil_b64_rattle.so \
    && bazel shutdown)
  ```
- Verdict: **3/3 test targets PASSED** (`dsp_core_test`, `abseil_b64_base_test`, `abseil_b64_opt_test`), **0 axioms / 0 `admit` / 0 `sorry`** across all `.antt` files in `rattle_opt/`.
- `python3 /home/offlineartisan/rattle/docs/dsp/tools/dup_scan.py --min 2 --extra rattle_opt`: **0 duplicates of `dsp_core`**.
- **Rattle planted-bug check:** mutated `K_ENC_STD_LUT[12]` from `237` (`-19`) to `236` in `rattle_opt/opt/src/lib.rt` -> `bazel test --nocache_test_results //opt:abseil_b64_opt_test` **FAILED (exit 1)** (`expected type check_range ml_enc_std_ok 64 ≡ true`); restored and re-verified green.
- **`objdump -d` audit of `libabseil_b64_rattle.so`:**
  - `b64_encode_blocks_opt`: `ud2=0`, `pshufb/vpshufb=4`, `vec_alu=19`
  - `b64_encode_web_blocks_opt`: `ud2=0`, `pshufb/vpshufb=4`, `vec_alu=19`
  - `b64_decode_blocks_opt`: `ud2=0`, `pshufb/vpshufb=4`, `vec_alu=11`
  - `b64_decode_web_blocks_opt`: `ud2=0`, `pshufb/vpshufb=4`, `vec_alu=11`

### 2.3 Direct Native FFI Parity & Benchmarks (`taskset -c 4`)
- Harness: `rattle_opt/c_harness/test_rattle_ffi.cc` linked directly to `libabseil_b64_rattle.so` + Abseil static libraries.
- Parity: **`FFI_PARITY_PASS`** — all 22 block sizes (`0..1024` blocks) + 24,576 standard + 24,576 web-safe byte-corruption cases matched `0`-byte diff between `rattle-base`, `rattle-opt`, and Abseil!
- Initial `u8x16` variable-shift prototype inspection caught x86-64 scalarization via `objdump -d` (`0.50x`–`0.68x`); switching to `u32x4` uniform shifts via `ToBytes` (`from_le_bytes`/`to_le_bytes`) eliminated all scalarization:

| Payload | `rattle-base` encode | `rattle-opt` encode (128-bit SIMD) | Speedup | `rattle-base` decode | `rattle-opt` decode (128-bit SIMD) | Speedup |
|---|---:|---:|---:|---:|---:|---:|
| 63 B (21 blk) | 33.1 ns (1.90 GB/s) | 18.3 ns (3.44 GB/s) | **1.81x** | 36.9 ns (2.27 GB/s) | 21.1 ns (3.98 GB/s) | **1.75x** |
| 1023 B (341 blk) | 385.6 ns (2.65 GB/s) | 113.4 ns (9.02 GB/s) | **3.40x** | 486.2 ns (2.81 GB/s) | 132.2 ns (10.32 GB/s) | **3.68x** |
| 16383 B (5461 blk) | 6066.7 ns (2.70 GB/s) | 1668.1 ns (9.82 GB/s) | **3.64x** | 7577.0 ns (2.88 GB/s) | 1939.9 ns (11.26 GB/s) | **3.91x** |
| 65535 B (21845 blk) | 24086.5 ns (2.72 GB/s) | 6522.5 ns (10.05 GB/s) | **3.69x** | 30201.6 ns (2.89 GB/s) | 7691.8 ns (11.36 GB/s) | **3.93x** |

---

## Step 4 — Clean Native C++ SIMD Backport (`perf/simd-base64`, commit `57e9340e`)

### 4.1 Scope & Diff Hygiene
- Clean topic branch `perf/simd-base64` off `upstream/master` (`efcaa50a`), ZERO `rattle_opt/` / `.rt` / `.antt` leakage.
- Touched files (4):
  - `absl/strings/BUILD.bazel` (`+1` line: `"//absl/base:cpu_detect"`)
  - `absl/strings/CMakeLists.txt` (`+1` line: `absl::base_cpu_detect`)
  - `absl/strings/escaping.cc` (`+556/-6` lines: runtime-dispatched x86 AVX2 + SSSE3 Muła-Lemire kernels, AArch64 NEON `vld3q`/`vqtbl4q`/`vst4q` & `vld4q`/`vqtbl1q`/`vst3q` kernels, lock-free `ABSL_CONST_INIT std::atomic` dispatch using `absl::base_internal::GetCpuFeatures()`, and reference-capture fix `[..., &unbase64, ...]` in `Base64UnescapeInternal`)
  - `absl/strings/escaping_test.cc` (`+140` lines: `SimdBoundariesAndAlphabets`, `SimdDecodeInvalidBytesAndCrossAlphabet`, `SimdDecodeWhitespaceAndPadding`)
- `git clang-format --diff upstream/master`: clean (0 diffs).

### 4.2 Multi-Target Verification Matrix
All builds run with `-j2` and `-Werror`:

| Target / Config | Compiler / Flags | Outcome | Notes |
|---|---|---|---|
| x86-64 Linux Release C++17 (static) | `g++ 16.2.1 -O3 -std=c++17 -Werror` | **PASS (31/31)** | Runtime AVX2/SSSE3 dispatch; all 5 oracle SHA-256 exact match |
| x86-64 Linux Release C++17 (static) | `clang++ 23.1.5 -O3 -std=c++17 -Werror` | **PASS (31/31)** | Runtime AVX2/SSSE3 dispatch; all 5 oracle SHA-256 exact match |
| x86-64 Linux ASan + UBSan | `clang++ 23.1.5 -fsanitize=address,undefined -fno-omit-frame-pointer -Werror` | **PASS (31/31)** | 0 leaks, 0 OOB reads/writes, 0 UB |
| x86-64 Linux Debug C++20 | `g++ 16.2.1 -g -std=c++20 -Werror` | **PASS (32/32)** | Includes `Base64DeathTest.InPlaceUnescape` |
| x86-64 Linux Shared Libs | `g++ 16.2.1 -O3 -DBUILD_SHARED_LIBS=ON -Werror` | **PASS (31/31)** | Clean shared linking with `libabsl_base_cpu_detect.so` |
| x86-64 Pure Scalar Fallback | `g++ 16.2.1 -O3 -D__CUDA_ARCH__=800 -Werror` | **PASS (oracle 5/5 SHA-256)** | Verifies portable scalar path parity |
| AArch64 NEON (`aarch64-linux-musl`) | `zig c++ 0.17.1 -target aarch64-linux-musl -O3 -Werror` | **PASS (run, emulated via `qemu-aarch64-static`, correctness only)** | 34 NEON `tbl`/`ld3`/`st4`/`ld4`/`st3` insns emitted; all 5 oracle SHA-256 exact match; no ARM speed claim |
| WASM32 (`wasm32-wasi`) | `zig c++ 0.17.1 -target wasm32-wasi -O3 -Werror` | **PASS (compile-checked)** | Scalar fallback compiles cleanly |

### 4.3 Native Planted-Bug Checks (All 5/5 Caught)
1. `kEncStdOffsetLut` `-19 -> -18` (corrupts `'+'` encode): `absl_escaping_test` **FAIL (exit 1)**.
2. `kEncWebOffsetLut` `32 -> 31` (corrupts `'_'` encode): `absl_escaping_test` **FAIL (exit 1)**.
3. `kDecWebLoLut` `51 -> 0` (false-positive validation allowing `'/'` in web-safe SIMD): `absl_escaping_test` **FAIL (exit 1)**.
4. `kDecStdRollLut` `19 -> 18` (misdecodes `'+'` in std SIMD): `absl_escaping_test` **FAIL (exit 1)**.
5. NEON decode `special_delta` `33 -> 32`: `qemu-aarch64-static` oracle **FAIL** (`ORACLE ROUNDTRIP FAILURE at len=49`).

### 4.4 Cost Audit (Stack, Object & Linked Binary Size)
- Stack usage (`g++ 16.2.1 -O3 -std=c++17 -fstack-usage`):
  - `Base64UnescapeInternal<std::string>`: **`656 B` -> `16 B`** (`+96 B` inner char* helper + `32 B` AVX2 = **`144 B` max total, `-512 B` (-78%)** from fixing by-value `unbase64` capture!).
  - `Base64EncodeBlocksAvx2`, `Base64EncodeBlocksSsse3`, `Base64DecodeBlocksSsse3`: **`8 B` static** each.
  - `Base64DecodeBlocksAvx2`: **`32 B` static**.
  - `Base64EscapeInternal`: `32 B` -> `80 B` static.
- Object size (`size escaping.o`): `text=27,793 -> 30,282 (+2,489 B)`, `data=8 -> 24 (+16 B)`, `bss=0 -> 0`.
- Minimal linked executable calling `Base64Escape` + `Base64Unescape` (`size min_up min_new`): `text=157,591 -> 162,277 (+4,686 B, +2.97%)`, `data=1,680 -> 1,712 (+32 B)`, `bss=8 -> 48 (+40 B)` (includes `cpu_detect` + AVX2/SSSE3 kernels).

### 4.5 Interleaved ABAB Pinned Benchmarks (`taskset -c 4`, AMD Ryzen 9 7900X3D)
All arms verified identical 5/5 SHA-256 oracle digests. Default baseline x86-64 builds (no `-march=native`, runtime dispatch to AVX2/SSSE3):

**GCC 16.2.1 `-O3 -std=c++17` (default x86-64, ABAB pair A1/A2 vs B1/B2):**

| Workload | Upstream A1 / A2 | Native Backport B1 / B2 | Throughput (Backport) | Speedup (conservative / peak) |
|---|---:|---:|---:|---:|
| 16 B `std_enc` | 17.8 / 18.3 ns | 18.4 / 17.6 ns | 0.87–0.91 GB/s | ~1.00x (parity) |
| 16 B `std_dec` | 66.6 / 64.7 ns | 15.7 / 15.5 ns | 1.53–1.55 GB/s | **4.2x** (capture fix + SSSE3) |
| 16 B `web_dec` | 62.5 / 55.6 ns | 12.0 / 12.1 ns | 1.82–1.83 GB/s | **4.6x–5.2x** |
| 64 B `std_enc` | 32.9 / 33.4 ns | 19.8 / 18.1 ns | 3.24–3.53 GB/s | **1.66x–1.85x** |
| 64 B `std_dec` | 47.3 / 47.7 ns | 19.5 / 17.9 ns | 4.52–4.91 GB/s | **2.43x–2.66x** |
| 256 B `std_enc` | 90.5 / 95.0 ns | 29.4 / 25.6 ns | 8.70–10.00 GB/s | **3.08x–3.71x** |
| 256 B `std_dec` | 341.3 / 140.0 ns | 32.6 / 26.7 ns | 10.57–12.90 GB/s | **5.2x–10.5x** |
| 1 KiB `std_enc` | 535.3 / 723.6 ns | 79.7 / 62.3 ns | 12.86–16.43 GB/s | **6.7x–11.6x** |
| 1 KiB `std_dec` | 918.7 / 918.7 ns | 79.3 / 60.0 ns | 17.26–22.82 GB/s | **11.6x–15.3x** |
| 4 KiB `std_enc` | 2579.3 / 2573.9 ns | 211.5 / 149.9 ns | 19.36–27.32 GB/s | **12.2x–17.2x** |
| 4 KiB `std_dec` | 3342.1 / 3351.8 ns | 264.2 / 194.2 ns | 20.68–28.13 GB/s | **12.7x–17.3x** |
| 16 KiB `std_enc` | 9101.8 / 9078.4 ns | 833.8 / 633.7 ns | 19.65–25.86 GB/s | **10.9x–14.3x** |
| 16 KiB `std_dec` | 15905.1 / 13405.5 ns | 858.9 / 761.3 ns | 25.44–28.70 GB/s | **17.6x–18.5x** |
| 64 KiB `std_enc` | 46476.0 / 35783.2 ns | 2576.3 / 2376.5 ns | 25.44–27.58 GB/s | **15.1x–18.0x** |
| 64 KiB `web_enc` | 45997.0 / 32117.1 ns | 2463.4 / 2366.3 ns | 26.60–27.70 GB/s | **13.6x–18.7x** |
| 64 KiB `std_dec` | 58571.6 / 58814.0 ns | 3128.3 / 2936.1 ns | 27.93–29.76 GB/s | **18.7x–20.0x** |
| 64 KiB `web_dec` | 58508.9 / 58832.5 ns | 3134.9 / 3016.4 ns | 27.87–28.97 GB/s | **18.7x–19.5x** |
| `real_bm_websafe` enc (15370 B raw) | 8762.9 / 8467.0 ns | 579.6 / 564.0 ns | 26.52–27.25 GB/s | **15.0x–15.1x** |
| `real_bm_websafe` dec (20494 B b64) | 15475.9 / 15550.3 ns | 750.7 / 739.6 ns | 27.30–27.71 GB/s | **20.6x–21.0x** |
| `real_mime_76` dec (22424 B b64 w/ `\r\n`) | 18768.3 / 18959.8 ns | 9159.1 / 4217.9 ns | 2.45–5.32 GB/s | **2.05x–4.50x** |

**Clang 23.1.5 `-O3 -std=c++17` (default x86-64, C1 vs D1):**
- 16 B: `std_enc` `16.9 -> 16.7 ns` (1.01x), `std_dec` `17.8 -> 13.5 ns` (1.32x), `web_dec` `16.9 -> 12.1 ns` (1.40x)
- 64 B: `std_enc` `32.6 -> 18.5 ns` (1.76x), `std_dec` `38.7 -> 16.2 ns` (2.39x)
- 16 KiB: `std_enc` `8968.6 -> 846.6 ns` (10.6x), `std_dec` `15457.7 -> 850.8 ns` (18.2x)
- 64 KiB: `std_enc` `33260.7 -> 2719.9 ns` (**12.2x**, 24.09 GB/s), `std_dec` `56735.2 -> 3104.0 ns` (**18.3x**, 28.15 GB/s)
- `real_bm_websafe`: encode `8669.0 -> 640.7 ns` (**13.5x**, 23.99 GB/s), decode `14915.3 -> 761.7 ns` (**19.6x**, 26.91 GB/s)
- `real_mime_76`: decode `18110.2 -> 9101.0 ns` (**1.99x**, 2.46 GB/s)

**GCC 16.2.1 `-O3 -march=native` (E1):**
- 64 KiB: `std_enc` `2614.5 ns` (25.07 GB/s), `std_dec` `3028.3 ns` (28.86 GB/s)
- `real_bm_websafe`: encode `602.5 ns` (25.51 GB/s), decode `720.8 ns` (28.43 GB/s)

(Proof scope note: the Rattle proofs in `rattle_opt/` establish memory safety, termination, and RFC 4648 §4/§5 equivalence for the x86-64 Linux Rattle kernels only. The C++ SIMD backport in `absl/strings/escaping.cc` is verified by unit tests, ASan/UBSan, planted-bug checks, and the frozen SHA-256 oracle — not by Rattle's compiler.)
