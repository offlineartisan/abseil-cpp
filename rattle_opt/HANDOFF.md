# Handoff: `abseil/abseil-cpp` SIMD Base64 PR (`B7`)

## Staged Draft PR (Fork Only)

- **Fork Draft PR URL:** https://github.com/offlineartisan/abseil-cpp/pull/1
- **Fork Repo:** `offlineartisan/abseil-cpp` (`base: upstream-master`, `head: perf/simd-base64`, `draft: true`)
- **Clean Topic Branch Commit:** `57e9340e` (`perf/simd-base64` off `upstream/master` `efcaa50a`, 4 files changed, 0 Rattle leakage)
- **Proof Branch Commit:** `rattle-opt` (`https://github.com/offlineartisan/abseil-cpp/tree/2c9b38c65bf29da9cb2eb122a4d141aa522997e5/rattle_opt`, verified HTTP `200`)
- **Final PR Title:** `Add runtime-dispatched AVX2, SSSE3, and NEON SIMD paths for Base64 escape/unescape`
- **PR Body File:** `/home/offlineartisan/code/rattle-scratchpad/abseil-cpp/rattle_opt/PR_BODY.md`
- **Untificate Lint Score:** `0.24` violations/100w (`passed: true`, `next_step: "stop"`, `em_dash: 0`, `semicolon: 0`, `marketing_adjective: 0`, `banned_word: 0`)

## Target Upstream Repo & Pre-Submission Gate

- **Upstream Repo:** `abseil/abseil-cpp`
- **Upstream Base Branch:** `master` (tested against `efcaa50a`)
- **License:** Apache-2.0 (root `LICENSE` and all touched files)
- **AI Policy:** None found in `CONTRIBUTING.md`, `README.md`, `FAQ.md`, or `.github/`
- **Human Gate — Google CLA Required:** `CONTRIBUTING.md:11-15` requires a signed Google Contributor License Agreement at `https://cla.developers.google.com/` before submitting to `abseil/abseil-cpp`.
- **No upstream action taken:** Zero PRs, issues, or comments were posted to `abseil/abseil-cpp`.

## Headline Results

### Rattle Proof & Direct FFI (`rattle-opt` branch, x86-64 Linux)
- **Proof Verdict:** **3/3 PASSED** (`@rattle_dsp_proofs//dsp_core:dsp_core_test`, `//base:abseil_b64_base_test`, `//opt:abseil_b64_opt_test`), **0 axioms**, **0 `dup_scan.py` duplicates**, **0 `ud2` traps** in all 4 compiled SIMD kernels (`4` `pshufb/vpshufb`, `19`/`11` vector ALU insns).
- **Rattle Planted-Bug Check:** Corrupting `K_ENC_STD_LUT[12]` (`237 -> 236`) failed `//opt:abseil_b64_opt_test` (exit 1).
- **Direct FFI (`test_rattle_ffi.cc` -> `libabseil_b64_rattle.so`):** 0-byte diff across 22 sizes + 49,152 corruption cases; 64 KiB `rattle-opt` vs `rattle-base`: **3.69x** encode (`10.05 GB/s`), **3.93x** decode (`11.36 GB/s`).

### Native C++ SIMD Backport (`perf/simd-base64`, AMD Ryzen 9 7900X3D, `taskset -c 4`, default baseline x86-64 builds, interleaved ABAB 31-round median)
- **64 KiB std encode:** `g++ 16.2.1 -O3`: `35.8-46.5 us -> 2.38-2.58 us` (**15.1-18.0x**, `25.4-27.6 GB/s`); `clang++ 23.1.5 -O3`: `33.3 us -> 2.72 us` (**12.2x**, `24.1 GB/s`).
- **64 KiB std decode:** `g++ 16.2.1 -O3`: `58.6-58.8 us -> 2.94-3.13 us` (**18.7-20.0x**, `27.9-29.8 GB/s`); `clang++ 23.1.5 -O3`: `56.7 us -> 3.10 us` (**18.3x**, `28.2 GB/s`).
- **WebSafe 15.4 KiB encode / 20.5 KiB decode (`escaping_benchmark.cc` payload):** `g++`: **15.0-15.1x** encode (`26.5-27.3 GB/s`), **20.6-21.0x** decode (`27.3-27.7 GB/s`); `clang++`: **13.5x** encode (`24.0 GB/s`), **19.6x** decode (`26.9 GB/s`).
- **MIME 76-char CRLF 22.4 KiB decode:** `g++`: **2.05-4.5x**; `clang++`: **1.99x**.
- **Short 16 B inputs:** std encode ~1.0x parity (`17.8-18.3 -> 17.6-18.4 ns` GCC, `16.9 -> 16.7 ns` Clang); std decode **4.2x** faster on GCC (`64.7-66.6 -> 15.5-15.7 ns`) and **1.32x** on Clang (`17.8 -> 13.5 ns`).
- **Cost Audit:** `escaping.o` `.text` `+2,489 B` (`27,793 -> 30,282 B`), minimal linked binary `.text` `+4,686 B` (`+2.97%`), `Base64UnescapeInternal<std::string>` stack drops **`656 B -> 16 B`** (`144 B` max total, `-512 B` / `-78%`).

### Multi-Target Verification & Planted-Bug Checks
- `absl_escaping_test` PASSED on GCC 16.2.1 Release C++17 static (31/31 `-Werror`), GCC 16.2.1 Shared Libs (31/31 `-Werror`), GCC 16.2.1 Debug C++20 (32/32 `-Werror`, incl. death tests), Clang 23.1.5 Release C++17 (31/31 `-Werror`), and Clang 23.1.5 ASan + UBSan (31/31 `-Werror`, 0 leaks/OOB/UB).
- Frozen SHA-256 oracle (5/5 digests) matched on x86-64 AVX2/SSSE3, x86-64 scalar fallback, and AArch64 NEON (`zig c++ -target aarch64-linux-musl -O3 -Werror`, run under `qemu-aarch64-static`, correctness only, 34 NEON `tbl`/`ld3`/`st4`/`ld4`/`st3` instructions).
- `wasm32-wasi` scalar fallback compiled cleanly (`zig c++ -target wasm32-wasi -O3 -Werror`).
- **5/5 native planted-bug mutations** (`kEncStdOffsetLut`, `kEncWebOffsetLut`, `kDecWebLoLut` false-positive, `kDecStdRollLut`, NEON `special_delta`) caught by tests/QEMU oracle.
- **Proof Scope:** Rattle proofs cover only the x86-64 Linux Rattle kernels in `rattle_opt/`; the C++ backport is verified by the tests, sanitizers, and parity harness above.

## Ready-to-Approve Upstream Submission Command

After confirming your Google CLA at `https://cla.developers.google.com/` and reviewing the fork draft PR (`https://github.com/offlineartisan/abseil-cpp/pull/1`), submit upstream with:

```bash
cd /home/offlineartisan/code/rattle-scratchpad/abseil-cpp && \
gh pr create \
  --repo abseil/abseil-cpp \
  --base master \
  --head offlineartisan:perf/simd-base64 \
  --title "Add runtime-dispatched AVX2, SSSE3, and NEON SIMD paths for Base64 escape/unescape" \
  --body-file /home/offlineartisan/code/rattle-scratchpad/abseil-cpp/rattle_opt/PR_BODY.md
```
