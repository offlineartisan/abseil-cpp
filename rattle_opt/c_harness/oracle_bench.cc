#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "absl/strings/escaping.h"
#include "absl/strings/internal/escaping_test_common.h"

namespace {

// Minimal deterministic SHA-256 for oracle freezing (no external deps).
class Sha256 {
 public:
  Sha256() {
    h_[0] = 0x6a09e667u;
    h_[1] = 0xbb67ae85u;
    h_[2] = 0x3c6ef372u;
    h_[3] = 0xa54ff53au;
    h_[4] = 0x510e527fu;
    h_[5] = 0x9b05688cu;
    h_[6] = 0x1f83d9abu;
    h_[7] = 0x5be0cd19u;
  }

  void Update(const void* data, size_t len) {
    const auto* p = static_cast<const uint8_t*>(data);
    total_bits_ += static_cast<uint64_t>(len) * 8u;
    while (len > 0) {
      size_t take = std::min(len, 64 - buf_len_);
      std::memcpy(buf_ + buf_len_, p, take);
      buf_len_ += take;
      p += take;
      len -= take;
      if (buf_len_ == 64) {
        Transform(buf_);
        buf_len_ = 0;
      }
    }
  }

  void UpdateU64(uint64_t v) {
    uint8_t b[8];
    for (int i = 0; i < 8; ++i) b[i] = static_cast<uint8_t>((v >> (i * 8)) & 0xFFu);
    Update(b, 8);
  }

  std::string FinalHex() {
    uint8_t pad = 0x80;
    Update(&pad, 1);
    total_bits_ -= 8;  // Don't count pad byte in message length.
    uint8_t zero = 0;
    while (buf_len_ != 56) {
      Update(&zero, 1);
      total_bits_ -= 8;
    }
    uint8_t len_be[8];
    for (int i = 0; i < 8; ++i) {
      len_be[i] = static_cast<uint8_t>((total_bits_ >> (56 - i * 8)) & 0xFFu);
    }
    for (int i = 0; i < 8; ++i) buf_[56 + i] = len_be[i];
    Transform(buf_);
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (uint32_t w : h_) oss << std::setw(8) << w;
    return oss.str();
  }

 private:
  static uint32_t Rotr(uint32_t x, uint32_t n) { return (x >> n) | (x << (32 - n)); }

  void Transform(const uint8_t block[64]) {
    static constexpr uint32_t kK[64] = {
        0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
        0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
        0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
        0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
        0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
        0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
        0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
        0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u,
    };
    uint32_t w[64];
    for (int i = 0; i < 16; ++i) {
      w[i] = (uint32_t{block[4 * i]} << 24) | (uint32_t{block[4 * i + 1]} << 16) |
             (uint32_t{block[4 * i + 2]} << 8) | uint32_t{block[4 * i + 3]};
    }
    for (int i = 16; i < 64; ++i) {
      uint32_t s0 = Rotr(w[i - 15], 7) ^ Rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
      uint32_t s1 = Rotr(w[i - 2], 17) ^ Rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
      w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t a = h_[0], b = h_[1], c = h_[2], d = h_[3];
    uint32_t e = h_[4], f = h_[5], g = h_[6], h = h_[7];
    for (int i = 0; i < 64; ++i) {
      uint32_t S1 = Rotr(e, 6) ^ Rotr(e, 11) ^ Rotr(e, 25);
      uint32_t ch = (e & f) ^ ((~e) & g);
      uint32_t t1 = h + S1 + ch + kK[i] + w[i];
      uint32_t S0 = Rotr(a, 2) ^ Rotr(a, 13) ^ Rotr(a, 22);
      uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
      uint32_t t2 = S0 + maj;
      h = g; g = f; f = e; e = d + t1;
      d = c; c = b; b = a; a = t1 + t2;
    }
    h_[0] += a; h_[1] += b; h_[2] += c; h_[3] += d;
    h_[4] += e; h_[5] += f; h_[6] += g; h_[7] += h;
  }

  uint32_t h_[8];
  uint8_t buf_[64];
  size_t buf_len_ = 0;
  uint64_t total_bits_ = 0;
};

std::string MakeDetBytes(size_t n, uint64_t seed) {
  std::string s(n, '\0');
  uint64_t x = seed ^ 0x9e3779b97f4a7c15ULL;
  for (size_t i = 0; i < n; ++i) {
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    s[i] = static_cast<char>((x * 0x2545F4914F6CDD1DULL) >> 56);
  }
  return s;
}

template <typename Fn>
double BenchMedianNs(Fn&& fn, int inner_iters, int rounds = 31) {
  // Warmup
  for (int i = 0; i < 3; ++i) {
    for (int j = 0; j < inner_iters; ++j) fn();
  }
  std::vector<double> samples;
  samples.reserve(rounds);
  for (int r = 0; r < rounds; ++r) {
    auto t0 = std::chrono::steady_clock::now();
    for (int j = 0; j < inner_iters; ++j) fn();
    auto t1 = std::chrono::steady_clock::now();
    double ns = std::chrono::duration<double, std::nano>(t1 - t0).count() / inner_iters;
    samples.push_back(ns);
  }
  std::sort(samples.begin(), samples.end());
  return samples[samples.size() / 2];
}

void RunOracle() {
  Sha256 h_std_enc, h_web_enc, h_std_dec, h_web_dec, h_edge;
  size_t total_cases = 0;

  // 1. Lengths 0..300 + large boundary lengths
  std::vector<size_t> lengths;
  for (size_t n = 0; n <= 300; ++n) lengths.push_back(n);
  for (size_t n : {511, 512, 513, 1023, 1024, 1025, 4095, 4096, 4097, 65536}) {
    lengths.push_back(n);
  }
  for (size_t n : lengths) {
    std::string raw = MakeDetBytes(n, 0x1000 + n);
    std::string std_enc = absl::Base64Escape(raw);
    std::string web_enc = absl::WebSafeBase64Escape(raw);
    h_std_enc.UpdateU64(std_enc.size());
    h_std_enc.Update(std_enc.data(), std_enc.size());
    h_web_enc.UpdateU64(web_enc.size());
    h_web_enc.Update(web_enc.data(), web_enc.size());

    std::string std_dec, web_dec;
    bool ok1 = absl::Base64Unescape(std_enc, &std_dec);
    bool ok2 = absl::WebSafeBase64Unescape(web_enc, &web_dec);
    if (!ok1 || std_dec != raw || !ok2 || web_dec != raw) {
      std::fprintf(stderr, "ORACLE ROUNDTRIP FAILURE at len=%zu\n", n);
      std::exit(1);
    }
    h_std_dec.UpdateU64(ok1 ? 1 : 0);
    h_std_dec.UpdateU64(std_dec.size());
    h_std_dec.Update(std_dec.data(), std_dec.size());
    h_web_dec.UpdateU64(ok2 ? 1 : 0);
    h_web_dec.UpdateU64(web_dec.size());
    h_web_dec.Update(web_dec.data(), web_dec.size());
    ++total_cases;
  }

  // 2. All 256 single bytes and all 256x256 byte pairs in one 131072-byte buffer
  {
    std::string all_pairs;
    all_pairs.reserve(256 * 256 * 2 + 256);
    for (int a = 0; a < 256; ++a) all_pairs.push_back(static_cast<char>(a));
    for (int a = 0; a < 256; ++a) {
      for (int b = 0; b < 256; ++b) {
        all_pairs.push_back(static_cast<char>(a));
        all_pairs.push_back(static_cast<char>(b));
      }
    }
    std::string enc = absl::Base64Escape(all_pairs);
    std::string wenc = absl::WebSafeBase64Escape(all_pairs);
    std::string dec, wdec;
    bool ok1 = absl::Base64Unescape(enc, &dec);
    bool ok2 = absl::WebSafeBase64Unescape(wenc, &wdec);
    if (!ok1 || dec != all_pairs || !ok2 || wdec != all_pairs) {
      std::fprintf(stderr, "ORACLE ALL_PAIRS FAILURE\n");
      std::exit(1);
    }
    h_std_enc.Update(enc.data(), enc.size());
    h_web_enc.Update(wenc.data(), wenc.size());
    h_std_dec.Update(dec.data(), dec.size());
    h_web_dec.Update(wdec.data(), wdec.size());
  }

  // 3. Edge cases: every byte 0..255 injected at every offset 0..95 of a 96-char valid Base64 string,
  //    MIME line-wrapped inputs, whitespace, '.' and '=' padding, non-canonical trailing bits.
  std::string base96(96, 'A');
  for (size_t i = 0; i < 96; ++i) {
    static constexpr char kStd[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    base96[i] = kStd[(i * 7 + 3) & 63];
  }
  for (size_t pos = 0; pos < 96; ++pos) {
    for (int c = 0; c < 256; ++c) {
      std::string s = base96;
      s[pos] = static_cast<char>(c);
      std::string out1, out2;
      bool ok1 = absl::Base64Unescape(s, &out1);
      bool ok2 = absl::WebSafeBase64Unescape(s, &out2);
      h_edge.UpdateU64(ok1 ? 1 : 0);
      h_edge.UpdateU64(out1.size());
      h_edge.Update(out1.data(), out1.size());
      h_edge.UpdateU64(ok2 ? 1 : 0);
      h_edge.UpdateU64(out2.size());
      h_edge.Update(out2.data(), out2.size());
    }
  }

  // MIME line-wrapped decode
  {
    std::string raw = MakeDetBytes(1000, 0xCAFE);
    std::string enc = absl::Base64Escape(raw);
    std::string mime;
    for (size_t i = 0; i < enc.size(); i += 76) {
      mime.append(enc, i, std::min<size_t>(76, enc.size() - i));
      mime.append("\r\n");
    }
    std::string dec;
    bool ok = absl::Base64Unescape(mime, &dec);
    if (!ok || dec != raw) {
      std::fprintf(stderr, "ORACLE MIME FAILURE\n");
      std::exit(1);
    }
    h_edge.UpdateU64(ok ? 1 : 0);
    h_edge.Update(dec.data(), dec.size());
  }

  // Non-canonical trailing bits & dot padding
  for (std::string_view tc : {"AB==", "AB..", "AB=.", "AB", "ABC=", "ABC.", "ABC",
                              "AAAA\t\n\r\f\v BBBB==", " A A A A ", "YQ= =",
                              "AAAA====", "A", "AAAAA", "AAAA=",
                              "++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++",
                              "////////////////////////////////////////////////////////////////",
                              "----------------------------------------------------------------",
                              "________________________________________________________________"}) {
    std::string o1, o2;
    bool ok1 = absl::Base64Unescape(tc, &o1);
    bool ok2 = absl::WebSafeBase64Unescape(tc, &o2);
    h_edge.UpdateU64(ok1 ? 1 : 0);
    h_edge.UpdateU64(o1.size());
    h_edge.Update(o1.data(), o1.size());
    h_edge.UpdateU64(ok2 ? 1 : 0);
    h_edge.UpdateU64(o2.size());
    h_edge.Update(o2.data(), o2.size());
  }

  std::printf("ORACLE_CASES=%zu\n", total_cases);
  std::printf("SHA256_STD_ENC=%s\n", h_std_enc.FinalHex().c_str());
  std::printf("SHA256_WEB_ENC=%s\n", h_web_enc.FinalHex().c_str());
  std::printf("SHA256_STD_DEC=%s\n", h_std_dec.FinalHex().c_str());
  std::printf("SHA256_WEB_DEC=%s\n", h_web_dec.FinalHex().c_str());
  std::printf("SHA256_EDGE=%s\n", h_edge.FinalHex().c_str());
}

void RunBench() {
  volatile size_t sink = 0;
  auto bench_size = [&](size_t sz, int iters) {
    std::string raw = MakeDetBytes(sz, 0xBEEF + sz);
    std::string std_enc = absl::Base64Escape(raw);
    std::string web_enc = absl::WebSafeBase64Escape(raw);
    std::string out;
    out.reserve(sz + 64);

    double t_std_enc = BenchMedianNs([&]() {
      std::string r = absl::Base64Escape(raw);
      sink += r.size() + static_cast<unsigned char>(r.empty() ? 0 : r.back());
    }, iters);

    double t_web_enc = BenchMedianNs([&]() {
      std::string r = absl::WebSafeBase64Escape(raw);
      sink += r.size() + static_cast<unsigned char>(r.empty() ? 0 : r.back());
    }, iters);

    double t_std_dec = BenchMedianNs([&]() {
      bool ok = absl::Base64Unescape(std_enc, &out);
      sink += (ok ? out.size() : 0) + static_cast<unsigned char>(out.empty() ? 0 : out.back());
    }, iters);

    double t_web_dec = BenchMedianNs([&]() {
      bool ok = absl::WebSafeBase64Unescape(web_enc, &out);
      sink += (ok ? out.size() : 0) + static_cast<unsigned char>(out.empty() ? 0 : out.back());
    }, iters);

    std::printf("BENCH size=%6zu | std_enc=%9.1f ns (%6.2f GB/s) | web_enc=%9.1f ns (%6.2f GB/s) | std_dec=%9.1f ns (%6.2f GB/s) | web_dec=%9.1f ns (%6.2f GB/s)\n",
                sz,
                t_std_enc, sz / t_std_enc,
                t_web_enc, sz / t_web_enc,
                t_std_dec, std_enc.size() / t_std_dec,
                t_web_dec, web_enc.size() / t_web_dec);
  };

  bench_size(16, 50000);
  bench_size(64, 20000);
  bench_size(256, 10000);
  bench_size(1024, 5000);
  bench_size(4096, 1500);
  bench_size(16384, 500);
  bench_size(65536, 150);

  // Real workload 1: upstream BM_WebSafeBase64Escape_string payload
  std::string raw_bm;
  for (int i = 0; i < 10; ++i) {
    for (const auto& tc : absl::strings_internal::base64_strings()) {
      raw_bm.append(tc.plaintext);
    }
  }
  std::string enc_bm = absl::WebSafeBase64Escape(raw_bm);
  std::string dec_bm;
  double t_bm_enc = BenchMedianNs([&]() {
    std::string r = absl::WebSafeBase64Escape(raw_bm);
    sink += r.size();
  }, 500);
  double t_bm_dec = BenchMedianNs([&]() {
    bool ok = absl::WebSafeBase64Unescape(enc_bm, &dec_bm);
    sink += ok ? dec_bm.size() : 0;
  }, 500);
  std::printf("BENCH real_bm_websafe (%zu B raw, %zu B b64) | enc=%9.1f ns (%6.2f GB/s) | dec=%9.1f ns (%6.2f GB/s)\n",
              raw_bm.size(), enc_bm.size(), t_bm_enc, raw_bm.size() / t_bm_enc, t_bm_dec, enc_bm.size() / t_bm_dec);

  // Real workload 2: MIME 76-char line-wrapped 16 KiB decode
  std::string raw_16k = MakeDetBytes(16384, 0xFACE);
  std::string enc_16k = absl::Base64Escape(raw_16k);
  std::string mime_16k;
  for (size_t i = 0; i < enc_16k.size(); i += 76) {
    mime_16k.append(enc_16k, i, std::min<size_t>(76, enc_16k.size() - i));
    mime_16k.append("\r\n");
  }
  double t_mime_dec = BenchMedianNs([&]() {
    bool ok = absl::Base64Unescape(mime_16k, &dec_bm);
    sink += ok ? dec_bm.size() : 0;
  }, 400);
  std::printf("BENCH real_mime_76 (%zu B b64) | dec=%9.1f ns (%6.2f GB/s)\n",
              mime_16k.size(), t_mime_dec, mime_16k.size() / t_mime_dec);

  if (sink == 0xdeadbeefULL) std::printf("sink=%zu\n", static_cast<size_t>(sink));
}

}  // namespace

int main(int argc, char** argv) {
  bool do_oracle = true;
  bool do_bench = true;
  for (int i = 1; i < argc; ++i) {
    if (std::strcmp(argv[i], "--oracle-only") == 0) do_bench = false;
    if (std::strcmp(argv[i], "--bench-only") == 0) do_oracle = false;
  }
  if (do_oracle) RunOracle();
  if (do_bench) RunBench();
  return 0;
}
