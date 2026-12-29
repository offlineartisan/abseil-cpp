#ifndef ABSEIL_B64_RATTLE_H_
#define ABSEIL_B64_RATTLE_H_

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Standard RFC 4648 §4 scalar Base64 block encoder (3*blocks -> 4*blocks).
// Preconditions: src_ptr non-NULL with src_len >= 3*blocks,
//                dst_ptr non-NULL with dst_len >= 4*blocks, non-aliasing.
void abseil_b64_encode_blocks_base(const uint8_t* src_ptr, size_t src_len,
                                   uint8_t* dst_ptr, size_t dst_len,
                                   size_t blocks);

// Standard RFC 4648 §4 SIMD Muła-Lemire Base64 block encoder (3*blocks -> 4*blocks).
// Preconditions: same as abseil_b64_encode_blocks_base.
void abseil_b64_encode_blocks_opt(const uint8_t* src_ptr, size_t src_len,
                                  uint8_t* dst_ptr, size_t dst_len,
                                  size_t blocks);

// Web-safe RFC 4648 §5 scalar Base64 block encoder (3*blocks -> 4*blocks).
// Preconditions: same as abseil_b64_encode_blocks_base.
void abseil_b64_encode_web_blocks_base(const uint8_t* src_ptr, size_t src_len,
                                       uint8_t* dst_ptr, size_t dst_len,
                                       size_t blocks);

// Web-safe RFC 4648 §5 SIMD Muła-Lemire Base64 block encoder (3*blocks -> 4*blocks).
// Preconditions: same as abseil_b64_encode_blocks_base.
void abseil_b64_encode_web_blocks_opt(const uint8_t* src_ptr, size_t src_len,
                                      uint8_t* dst_ptr, size_t dst_len,
                                      size_t blocks);

// Standard RFC 4648 §4 scalar Base64 block decoder (4*blocks -> 3*blocks).
// Returns number of valid 4-char blocks decoded (k <= blocks).
// Preconditions: src_ptr non-NULL with src_len >= 4*blocks,
//                dst_ptr non-NULL with dst_len >= 3*blocks, non-aliasing.
size_t abseil_b64_decode_blocks_base(const uint8_t* src_ptr, size_t src_len,
                                     uint8_t* dst_ptr, size_t dst_len,
                                     size_t blocks);

// Standard RFC 4648 §4 SIMD Muła-Lemire Base64 block decoder (4*blocks -> 3*blocks).
// Returns number of valid 4-char blocks decoded (k <= blocks).
// Preconditions: same as abseil_b64_decode_blocks_base.
size_t abseil_b64_decode_blocks_opt(const uint8_t* src_ptr, size_t src_len,
                                    uint8_t* dst_ptr, size_t dst_len,
                                    size_t blocks);

// Web-safe RFC 4648 §5 scalar Base64 block decoder (4*blocks -> 3*blocks).
// Preconditions: same as abseil_b64_decode_blocks_base.
size_t abseil_b64_decode_web_blocks_base(const uint8_t* src_ptr, size_t src_len,
                                         uint8_t* dst_ptr, size_t dst_len,
                                         size_t blocks);

// Web-safe RFC 4648 §5 SIMD Muła-Lemire Base64 block decoder (4*blocks -> 3*blocks).
// Preconditions: same as abseil_b64_decode_blocks_base.
size_t abseil_b64_decode_web_blocks_opt(const uint8_t* src_ptr, size_t src_len,
                                        uint8_t* dst_ptr, size_t dst_len,
                                        size_t blocks);

#ifdef __cplusplus
}
#endif

#endif  // ABSEIL_B64_RATTLE_H_
