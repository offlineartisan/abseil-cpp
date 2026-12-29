#!/usr/bin/env python3
"""Generate and exhaustively verify Muła-Lemire Base64 (RFC 4648 §4 & §5) SIMD LUTs."""

import sys

STD_ALPHA = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"
WEB_ALPHA = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_"


def gen_encode_offset_lut(alpha: bytes) -> list[int]:
    """Generate 16-byte Muła-Lemire encode offset LUT indexed by:
       idx = max(x - 51, 0) + (1 if x >= 26 else 0), for x in 0..63.
    """
    lut: list[int | None] = [None] * 16
    for x in range(64):
        idx = max(x - 51, 0) + (1 if x >= 26 else 0)
        assert 0 <= idx < 16
        off = (alpha[x] - x) & 0xFF
        if lut[idx] is None:
            lut[idx] = off
        else:
            assert lut[idx] == off, f"collision at x={x}, idx={idx}"
    return [0 if v is None else v for v in lut]


def gen_decode_luts(alpha: bytes, special_char: int) -> tuple[list[int], list[int], list[int], int]:
    """Generate 16-byte Muła-Lemire (lut_lo, lut_hi, lut_roll, special_delta) for 256 ASCII bytes.
    Validation: (lut_lo[c & 0xF] & lut_hi[c >> 4]) == 0 iff c is in alpha.
    Value: (c + lut_roll[c >> 4] + (special_delta if c == special_char else 0)) & 0xFF == alpha.index(c).
    """
    val_map = {b: i for i, b in enumerate(alpha)}
    # Assign bitmasks to high-nibble invalidity classes:
    # bit 0 (0x01): hi == 2 invalid low nibbles
    # bit 1 (0x02): hi == 3 invalid low nibbles
    # bit 2 (0x04): hi in {4, 6} invalid low nibbles (lo == 0)
    # bit 3 (0x08): hi == 5 invalid low nibbles
    # bit 4 (0x10): hi in {0, 1, 8..15} (all low nibbles invalid)
    # bit 5 (0x20): hi == 7 invalid low nibbles
    hi_bits = {
        0: 0x10, 1: 0x10,
        2: 0x01, 3: 0x02,
        4: 0x04, 5: 0x08,
        6: 0x04, 7: 0x20,
    }
    for h in range(8, 16):
        hi_bits[h] = 0x10

    lut_hi = [hi_bits[h] for h in range(16)]
    lut_lo = [0] * 16
    for h in range(16):
        for l in range(16):
            c = (h << 4) | l
            if c not in val_map:
                lut_lo[l] |= lut_hi[h]

    # Verify exact validation across all 256 byte values!
    for c in range(256):
        is_valid = (lut_lo[c & 0xF] & lut_hi[c >> 4]) == 0
        assert is_valid == (c in val_map), f"validation mismatch for c=0x{c:02x}"

    # Compute lut_roll[hi] for all non-special valid chars, then special_delta for special_char.
    lut_roll = [0] * 16
    seen = [False] * 16
    for c, v in val_map.items():
        if c == special_char:
            continue
        h = c >> 4
        off = (v - c) & 0xFF
        if not seen[h]:
            lut_roll[h] = off
            seen[h] = True
        else:
            assert lut_roll[h] == off, f"roll collision at c=0x{c:02x}, hi={h}"

    special_delta = (val_map[special_char] - special_char - lut_roll[special_char >> 4]) & 0xFF

    # Exhaustively verify decode values for all 64 valid characters!
    for c, v in val_map.items():
        got = (c + lut_roll[c >> 4] + (special_delta if c == special_char else 0)) & 0xFF
        assert got == v, f"decode mismatch for c=0x{c:02x}: got {got}, want {v}"

    return lut_lo, lut_hi, lut_roll, special_delta


def fmt_i8(vals: list[int]) -> str:
    return ", ".join(str(v - 256 if v >= 128 else v) for v in vals)


def fmt_u8(vals: list[int]) -> str:
    return ", ".join(str(v) for v in vals)


def main() -> int:
    enc_std = gen_encode_offset_lut(STD_ALPHA)
    enc_web = gen_encode_offset_lut(WEB_ALPHA)
    std_lo, std_hi, std_roll, std_delta = gen_decode_luts(STD_ALPHA, ord("/"))
    web_lo, web_hi, web_roll, web_delta = gen_decode_luts(WEB_ALPHA, ord("_"))

    print("ALL 64+64 encode and 256+256 decode entries exhaustively verified!")
    print(f"ENC_STD u8:  [{fmt_u8(enc_std)}]")
    print(f"ENC_STD i8:  [{fmt_i8(enc_std)}]")
    print(f"ENC_WEB u8:  [{fmt_u8(enc_web)}]")
    print(f"ENC_WEB i8:  [{fmt_i8(enc_web)}]")
    print(f"DEC_STD lo:  [{fmt_u8(std_lo)}]")
    print(f"DEC_STD hi:  [{fmt_u8(std_hi)}]")
    print(f"DEC_STD roll u8: [{fmt_u8(std_roll)}]  i8: [{fmt_i8(std_roll)}]  special='/' (47) delta u8={std_delta} i8={std_delta-256 if std_delta>=128 else std_delta}")
    print(f"DEC_WEB lo:  [{fmt_u8(web_lo)}]")
    print(f"DEC_WEB hi:  [{fmt_u8(web_hi)}]")
    print(f"DEC_WEB roll u8: [{fmt_u8(web_roll)}]  i8: [{fmt_i8(web_roll)}]  special='_' (95) delta u8={web_delta} i8={web_delta-256 if web_delta>=128 else web_delta}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
