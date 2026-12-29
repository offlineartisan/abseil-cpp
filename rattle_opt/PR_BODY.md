Add SIMD fast paths for RFC 4648 Base64 encoding and decoding in `absl/strings/escaping.cc`. This covers `Base64Escape`, `WebSafeBase64Escape`, `Base64Unescape`, and `WebSafeBase64Unescape`.

### Summary of changes

- **x86 SSSE3 and AVX2 (`absl/strings/escaping.cc`)**: Add Mula-Lemire block loops for 12-to-16 and 24-to-32 encoding, plus 16-to-12 and 32-to-24 decoding. Functions use `__attribute__((target("ssse3")))` and `__attribute__((target("avx2")))` with lock-free `ABSL_CONST_INIT std::atomic` dispatch via `absl::base_internal::GetCpuFeatures()`. This follows `absl/random/internal/chacha_impl.cc` so default baseline x86-64 builds select AVX2 or SSSE3 at runtime.
- **AArch64 NEON (`absl/strings/escaping.cc`)**: Add little-endian AArch64 NEON 48-to-64 encoding (`vld3q`, `vqtbl4q`, `vst4q`) and 64-to-48 decoding (`vld4q`, `vqtbl1q`, `vst3q`). Neither loop reads or writes past the buffer bounds.
- **Stack copy fix (`absl/strings/escaping.cc`)**: Capture `unbase64` by reference (`&unbase64`) in the `Base64UnescapeInternal` lambda. This removes a 256-byte stack copy on every call.
- **Build dependencies (`absl/strings/BUILD.bazel`, `absl/strings/CMakeLists.txt`)**: Add `//absl/base:cpu_detect` and `absl::base_cpu_detect` to `strings`.
- **Unit tests (`absl/strings/escaping_test.cc`)**:
  - `SimdBoundariesAndAlphabets` tests lengths 0 to 260 against an independent scalar encoder for both alphabets.
  - `SimdDecodeInvalidBytesAndCrossAlphabet` injects all 256 byte values across 11 positions in a 96-char SIMD block.
  - `SimdDecodeWhitespaceAndPadding` covers MIME 76-char CRLF wrapping, in-block whitespace, dot-padding, and invalid tail padding.

Edge cases hand off to the existing scalar loops without changing behavior. This includes MIME whitespace, optional `=` or `.` padding, non-canonical trailing bits, invalid characters, and short tails. Non-SIMD targets (WASM32, CUDA, big-endian) keep using the scalar loops.

### Benchmarks

Benchmarks ran on an AMD Ryzen 9 7900X3D (x86-64 Linux, pinned to core 4 via `taskset -c 4`). Timings are 31-round medians from interleaved ABAB runs against unmodified `master` (`efcaa50a`). All binaries used default baseline x86-64 builds without `-march=native`.

#### `g++ 16.2.1 -O3 -std=c++17` (default x86-64, runtime AVX2/SSSE3)

| Workload | Upstream | This PR | Speedup |
|---|---:|---:|---:|
| 16 B std encode | 17.8-18.3 ns | 17.6-18.4 ns | ~1.0x |
| 16 B std decode | 64.7-66.6 ns | 15.5-15.7 ns | 4.2x |
| 64 B std encode | 32.9-33.4 ns | 18.1-19.8 ns | 1.7-1.8x |
| 64 B std decode | 47.3-47.7 ns | 17.9-19.5 ns | 2.4-2.7x |
| 1 KiB std encode | 535-724 ns | 62.3-79.7 ns | 6.7-11.6x |
| 1 KiB std decode | 919 ns | 60.0-79.3 ns | 11.6-15.3x |
| 16 KiB std encode | 9.08-9.10 us | 0.63-0.83 us | 10.9-14.3x |
| 16 KiB std decode | 13.4-15.9 us | 0.76-0.86 us | 17.6-18.5x |
| 64 KiB std encode | 35.8-46.5 us | 2.38-2.58 us (25.4-27.6 GB/s) | 15.1-18.0x |
| 64 KiB std decode | 58.6-58.8 us | 2.94-3.13 us (27.9-29.8 GB/s) | 18.7-20.0x |
| WebSafe 15.4 KiB encode | 8.47-8.76 us | 0.56-0.58 us (26.5-27.3 GB/s) | 15.0-15.1x |
| WebSafe 20.5 KiB decode | 15.5-15.6 us | 0.74-0.75 us (27.3-27.7 GB/s) | 20.6-21.0x |
| MIME 76-char 22.4 KiB decode | 18.8-19.0 us | 4.22-9.16 us | 2.05-4.5x |

#### `clang++ 23.1.5 -O3 -std=c++17` (default x86-64, runtime AVX2/SSSE3)

| Workload | Upstream | This PR | Speedup |
|---|---:|---:|---:|
| 16 B std encode | 16.9 ns | 16.7 ns | 1.01x |
| 16 B std decode | 17.8 ns | 13.5 ns | 1.32x |
| 64 B std encode | 32.6 ns | 18.5 ns | 1.76x |
| 64 B std decode | 38.7 ns | 16.2 ns | 2.39x |
| 16 KiB std encode | 8.97 us | 0.85 us | 10.6x |
| 16 KiB std decode | 15.5 us | 0.85 us | 18.2x |
| 64 KiB std encode | 33.3 us | 2.72 us (24.1 GB/s) | 12.2x |
| 64 KiB std decode | 56.7 us | 3.10 us (28.2 GB/s) | 18.3x |
| WebSafe 15.4 KiB encode | 8.67 us | 0.64 us (24.0 GB/s) | 13.5x |
| WebSafe 20.5 KiB decode | 14.9 us | 0.76 us (26.9 GB/s) | 19.6x |
| MIME 76-char 22.4 KiB decode | 18.1 us | 9.10 us | 1.99x |

### Size and stack impact

- `escaping.o` (`g++ 16.2.1 -O3 -std=c++17`): `.text` grows from 27,793 to 30,282 B (+2,489 B).
- `escaping.o` data sections: `.data` grows from 8 to 24 B (+16 B), and `.bss` stays at 0 B.
- Minimal linked binary calling `Base64Escape` and `Base64Unescape`: `.text` grows by 4,686 B (+2.97%), including `absl_base_cpu_detect` and the AVX2/SSSE3 kernels.
- Stack usage (`-fstack-usage`): `Base64UnescapeInternal<std::string>` drops from 656 B to 16 B (144 B max total across helper and AVX2 decode).

### Verification and parity scope

- `absl_escaping_test` passed under `g++ 16.2.1` Release C++17 static (31/31) and shared libs (31/31), both with `-Werror`.
- `absl_escaping_test` passed under `g++ 16.2.1` Debug C++20 with `-Werror` (32/32, including `Base64DeathTest.InPlaceUnescape`).
- `absl_escaping_test` passed under `clang++ 23.1.5` Release C++17 (`-Werror`, 31/31) and ASan + UBSan (`-fsanitize=address,undefined -Werror`, 31/31, zero leaks or UB).
- A frozen SHA-256 parity harness matched unmodified `master` across 311 lengths (0 to 65,536) and all 65,536 byte pairs. It also checked 24,576 byte mutations, MIME CRLF, dot-padding, and whitespace on x86-64 AVX2/SSSE3, scalar fallback, and AArch64 NEON.
- AArch64 NEON (`zig c++ -target aarch64-linux-musl -O3 -Werror`) ran under `qemu-aarch64-static` for correctness only, with no ARM speed claim.
- The `wasm32-wasi` scalar fallback compiled cleanly (`zig c++ -target wasm32-wasi -O3 -std=c++17 -Werror`).

### Development notes and disclosure

This change was developed with AI assistance. During design, the Mula-Lemire lookup tables and 128-bit SIMD block logic were modeled and checked in Rattle on a separate branch (`rattle_opt/` at https://github.com/offlineartisan/abseil-cpp/tree/2c9b38c65bf29da9cb2eb122a4d141aa522997e5/rattle_opt). **Proof scope:** those Rattle proofs cover only the x86-64 Linux Rattle reference kernels in `rattle_opt/`. The C++ implementation in this PR is checked by the unit tests, sanitizers, and parity harness listed above, not by Rattle.
