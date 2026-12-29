#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "absl/strings/escaping.h"
#include "abseil_b64_rattle.h"

namespace {

std::vector<uint8_t> MakeDetBytes(size_t n, uint64_t seed) {
  std::vector<uint8_t> out(n);
  uint64_t x = seed ^ 0x9e3779b97f4a7c15ULL;
  for (size_t i = 0; i < n; ++i) {
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    out[i] = static_cast<uint8_t>((x * 0x2545F4914F6CDD1DULL) >> 56);
  }
  return out;
}

template <typename Fn>
double BenchMedianNs(Fn&& fn, int inner_iters, int rounds = 31) {
  for (int i = 0; i < 3; ++i) {
    for (int j = 0; j < inner_iters; ++j) fn();
  }
  std::vector<double> samples;
  samples.reserve(rounds);
  for (int r = 0; r < rounds; ++r) {
    auto t0 = std::chrono::steady_clock::now();
    for (int j = 0; j < inner_iters; ++j) fn();
    auto t1 = std::chrono::steady_clock::now();
    samples.push_back(std::chrono::duration<double, std::nano>(t1 - t0).count() / inner_iters);
  }
  std::sort(samples.begin(), samples.end());
  return samples[samples.size() / 2];
}

void VerifyParity() {
  std::vector<size_t> block_counts = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 15, 16, 17, 31, 32, 33, 64, 256, 4096};
  for (size_t blocks : block_counts) {
    const size_t raw_len = blocks * 3;
    const size_t b64_len = blocks * 4;
    auto raw = MakeDetBytes(raw_len, 0x5555 + blocks);
    std::string raw_str(reinterpret_cast<const char*>(raw.data()), raw_len);

    // 1. Standard Base64 Encode parity: Abseil vs rattle-base vs rattle-opt
    std::string absl_std = absl::Base64Escape(raw_str);
    std::vector<uint8_t> base_std(b64_len + 1), opt_std(b64_len + 1);
    abseil_b64_encode_blocks_base(raw.data(), raw_len, base_std.data(), b64_len, blocks);
    abseil_b64_encode_blocks_opt(raw.data(), raw_len, opt_std.data(), b64_len, blocks);
    if (absl_std.size() != b64_len ||
        (b64_len > 0 && (std::memcmp(absl_std.data(), base_std.data(), b64_len) != 0 ||
                         std::memcmp(absl_std.data(), opt_std.data(), b64_len) != 0))) {
      std::fprintf(stderr, "STD ENCODE MISMATCH at blocks=%zu\n", blocks);
      std::exit(1);
    }

    // 2. WebSafe Base64 Encode parity: Abseil vs rattle-base vs rattle-opt
    std::string absl_web = absl::WebSafeBase64Escape(raw_str);
    std::vector<uint8_t> base_web(b64_len + 1), opt_web(b64_len + 1);
    abseil_b64_encode_web_blocks_base(raw.data(), raw_len, base_web.data(), b64_len, blocks);
    abseil_b64_encode_web_blocks_opt(raw.data(), raw_len, opt_web.data(), b64_len, blocks);
    if (absl_web.size() != b64_len ||
        (b64_len > 0 && (std::memcmp(absl_web.data(), base_web.data(), b64_len) != 0 ||
                         std::memcmp(absl_web.data(), opt_web.data(), b64_len) != 0))) {
      std::fprintf(stderr, "WEB ENCODE MISMATCH at blocks=%zu\n", blocks);
      std::exit(1);
    }

    // 3. Standard Base64 Decode parity
    std::string absl_dec;
    bool ok = absl::Base64Unescape(absl_std, &absl_dec);
    std::vector<uint8_t> dec_base(raw_len + 1), dec_opt(raw_len + 1);
    size_t k_base = abseil_b64_decode_blocks_base(base_std.data(), b64_len, dec_base.data(), raw_len, blocks);
    size_t k_opt = abseil_b64_decode_blocks_opt(base_std.data(), b64_len, dec_opt.data(), raw_len, blocks);
    if (!ok || absl_dec != raw_str || k_base != blocks || k_opt != blocks ||
        (raw_len > 0 && (std::memcmp(raw.data(), dec_base.data(), raw_len) != 0 ||
                         std::memcmp(raw.data(), dec_opt.data(), raw_len) != 0))) {
      std::fprintf(stderr, "STD DECODE MISMATCH at blocks=%zu (k_base=%zu k_opt=%zu)\n", blocks, k_base, k_opt);
      std::exit(1);
    }

    // 4. WebSafe Base64 Decode parity
    std::string absl_wdec;
    bool wok = absl::WebSafeBase64Unescape(absl_web, &absl_wdec);
    size_t wk_base = abseil_b64_decode_web_blocks_base(base_web.data(), b64_len, dec_base.data(), raw_len, blocks);
    size_t wk_opt = abseil_b64_decode_web_blocks_opt(base_web.data(), b64_len, dec_opt.data(), raw_len, blocks);
    if (!wok || absl_wdec != raw_str || wk_base != blocks || wk_opt != blocks ||
        (raw_len > 0 && (std::memcmp(raw.data(), dec_base.data(), raw_len) != 0 ||
                         std::memcmp(raw.data(), dec_opt.data(), raw_len) != 0))) {
      std::fprintf(stderr, "WEB DECODE MISMATCH at blocks=%zu\n", blocks);
      std::exit(1);
    }
  }

  // 5. Exhaustive single-byte corruption check over a 24-block (96-byte) buffer across all 256 byte values
  const size_t blocks = 24;
  auto raw = MakeDetBytes(blocks * 3, 0x9999);
  std::vector<uint8_t> enc_std(blocks * 4), enc_web(blocks * 4);
  abseil_b64_encode_blocks_base(raw.data(), raw.size(), enc_std.data(), enc_std.size(), blocks);
  abseil_b64_encode_web_blocks_base(raw.data(), raw.size(), enc_web.data(), enc_web.size(), blocks);
  std::vector<uint8_t> d_base(blocks * 3), d_opt(blocks * 3);
  for (size_t pos = 0; pos < blocks * 4; ++pos) {
    for (int c = 0; c < 256; ++c) {
      auto s_std = enc_std;
      s_std[pos] = static_cast<uint8_t>(c);
      size_t kb = abseil_b64_decode_blocks_base(s_std.data(), s_std.size(), d_base.data(), d_base.size(), blocks);
      size_t ko = abseil_b64_decode_blocks_opt(s_std.data(), s_std.size(), d_opt.data(), d_opt.size(), blocks);
      if (kb != ko || (kb > 0 && std::memcmp(d_base.data(), d_opt.data(), kb * 3) != 0)) {
        std::fprintf(stderr, "STD CORRUPT PARITY MISMATCH pos=%zu c=%d kb=%zu ko=%zu\n", pos, c, kb, ko);
        std::exit(1);
      }

      auto s_web = enc_web;
      s_web[pos] = static_cast<uint8_t>(c);
      size_t wkb = abseil_b64_decode_web_blocks_base(s_web.data(), s_web.size(), d_base.data(), d_base.size(), blocks);
      size_t wko = abseil_b64_decode_web_blocks_opt(s_web.data(), s_web.size(), d_opt.data(), d_opt.size(), blocks);
      if (wkb != wko || (wkb > 0 && std::memcmp(d_base.data(), d_opt.data(), wkb * 3) != 0)) {
        std::fprintf(stderr, "WEB CORRUPT PARITY MISMATCH pos=%zu c=%d wkb=%zu wko=%zu\n", pos, c, wkb, wko);
        std::exit(1);
      }
    }
  }
  std::printf("FFI_PARITY_PASS: all %zu sizes + 24576 std + 24576 web corruption cases matched 0-byte diff!\n",
              block_counts.size());
}

void BenchFfi() {
  volatile uint64_t sink = 0;
  for (size_t blocks : {size_t{21}, size_t{341}, size_t{5461}, size_t{21845}}) {
    const size_t raw_len = blocks * 3;
    const size_t b64_len = blocks * 4;
    int iters = blocks <= 341 ? 5000 : (blocks <= 5461 ? 500 : 150);
    auto raw = MakeDetBytes(raw_len, 0x7777 + blocks);
    std::vector<uint8_t> enc(b64_len), dec(raw_len);
    abseil_b64_encode_blocks_base(raw.data(), raw_len, enc.data(), b64_len, blocks);

    double t_enc_base = BenchMedianNs([&]() {
      abseil_b64_encode_blocks_base(raw.data(), raw_len, enc.data(), b64_len, blocks);
      sink += enc[b64_len - 1];
    }, iters);
    double t_enc_opt = BenchMedianNs([&]() {
      abseil_b64_encode_blocks_opt(raw.data(), raw_len, enc.data(), b64_len, blocks);
      sink += enc[b64_len - 1];
    }, iters);
    double t_dec_base = BenchMedianNs([&]() {
      sink += abseil_b64_decode_blocks_base(enc.data(), b64_len, dec.data(), raw_len, blocks);
    }, iters);
    double t_dec_opt = BenchMedianNs([&]() {
      sink += abseil_b64_decode_blocks_opt(enc.data(), b64_len, dec.data(), raw_len, blocks);
    }, iters);

    std::printf("FFI_BENCH raw=%6zu B (%5zu blk) | enc_base=%8.1f ns (%5.2f GB/s) enc_opt=%8.1f ns (%5.2f GB/s, %4.2fx) | dec_base=%8.1f ns (%5.2f GB/s) dec_opt=%8.1f ns (%5.2f GB/s, %4.2fx)\n",
                raw_len, blocks,
                t_enc_base, raw_len / t_enc_base, t_enc_opt, raw_len / t_enc_opt, t_enc_base / t_enc_opt,
                t_dec_base, b64_len / t_dec_base, t_dec_opt, b64_len / t_dec_opt, t_dec_base / t_dec_opt);
  }
  if (sink == 0xdeadbeefULL) std::printf("sink=%llu\n", static_cast<unsigned long long>(sink));
}

}  // namespace

int main(int argc, char** argv) {
  VerifyParity();
  bool do_bench = true;
  for (int i = 1; i < argc; ++i) {
    if (std::strcmp(argv[i], "--no-bench") == 0) do_bench = false;
  }
  if (do_bench) BenchFfi();
  return 0;
}
