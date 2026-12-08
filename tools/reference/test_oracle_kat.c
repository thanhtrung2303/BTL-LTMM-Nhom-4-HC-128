#include "hc128_oracle.h"

#include <stdio.h>
#include <string.h>

static int decode_hex(const char *hex, uint8_t *out, size_t out_len)
{
    size_t i;

    for (i = 0; i < out_len; ++i) {
        unsigned int value;

        if (sscanf(hex + 2u * i, "%2x", &value) != 1) {
            return 1;
        }
        out[i] = (uint8_t)value;
    }
    return hex[2u * out_len] == '\0' ? 0 : 1;
}

static int run_vector(const char *id,
                      const char *key_hex,
                      const char *iv_hex,
                      const char *expected_hex)
{
    uint8_t key[16];
    uint8_t iv[16];
    uint8_t expected[64];
    uint8_t actual[64];
    hc128_oracle_ctx ctx;

    if (decode_hex(key_hex, key, sizeof(key)) != 0 ||
        decode_hex(iv_hex, iv, sizeof(iv)) != 0 ||
        decode_hex(expected_hex, expected, sizeof(expected)) != 0) {
        fprintf(stderr, "FAIL %s: invalid hexadecimal fixture\n", id);
        return 1;
    }
    if (hc128_oracle_init(&ctx, key, iv) != 0 ||
        hc128_oracle_keystream(&ctx, actual, sizeof(actual)) != 0) {
        fprintf(stderr, "FAIL %s: oracle returned an error\n", id);
        return 1;
    }
    if (memcmp(actual, expected, sizeof(actual)) != 0) {
        size_t i;

        for (i = 0; i < sizeof(actual); ++i) {
            if (actual[i] != expected[i]) {
                break;
            }
        }
        fprintf(stderr,
                "FAIL %s: first mismatch at byte %zu (expected %02x, got %02x)\n",
                id, i, expected[i], actual[i]);
        return 1;
    }

    printf("PASS %s: 64 keystream bytes matched\n", id);
    return 0;
}

int main(void)
{
    int failures = 0;

    failures += run_vector(
        "HC128-001",
        "00000000000000000000000000000000",
        "00000000000000000000000000000000",
        "82001573a003fd3b7fd72ffb0eaf63aac62f12deb629dca72785a66268ec758b1edb36900560898178e0ad009abf1f491330dc1c246e3d6cb264f6900271d59c");
    failures += run_vector(
        "HC128-002",
        "00000000000000000000000000000000",
        "01000000000000000000000000000000",
        "d59318c058e9dbb798ec658f046617642467fc36ec6e2cc8a7381c1b952ab4c923f13e328b906a0a687b75cebbf7149f11e0cde43f17b5ae948c6089ca46cfb5");
    failures += run_vector(
        "HC128-003",
        "55000000000000000000000000000000",
        "00000000000000000000000000000000",
        "a45182510a93b40431f92ab032f039067aa4b4bc0b482257729ff92b66e5c0cd560c0f31e883ccd3efb83d667fe0df6290173e599caacec56f8003aba0e5a6c9");

    if (failures != 0) {
        fprintf(stderr, "FAIL: %d HC-128 oracle KAT(s) failed\n", failures);
        return 1;
    }
    puts("PASS: all 3 HC-128 oracle KATs");
    return 0;
}
