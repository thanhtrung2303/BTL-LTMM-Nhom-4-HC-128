#include "hc128.h"
#include "hc128_oracle.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CASE_COUNT 100U
#define MAX_LEN 16384U
#define TV09_SEED 0x1282026u

static uint32_t rng_state = TV09_SEED;

static uint32_t next_random(void)
{
    uint32_t x = rng_state;

    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state = x;
    return x;
}

static void fill_random(uint8_t *buffer, size_t length)
{
    size_t i;

    for (i = 0; i < length; ++i) {
        buffer[i] = (uint8_t)next_random();
    }
}

static size_t choose_length(unsigned int case_index)
{
    static const size_t boundaries[] = {
        0U, 1U, 2U, 3U, 4U, 5U, 7U, 8U,
        15U, 16U, 17U, 31U, 32U, 33U, 63U, 64U,
        65U, 127U, 128U, 129U, 255U, 256U, 257U,
        511U, 512U, 513U, 1023U, 1024U, 1025U,
        4095U, 4096U, 4097U, MAX_LEN
    };

    if (case_index < sizeof(boundaries) / sizeof(boundaries[0])) {
        return boundaries[case_index];
    }
    return (size_t)(next_random() % (MAX_LEN + 1U));
}

static int compare_streams(const uint8_t *expected,
                           const uint8_t *actual,
                           size_t length,
                           unsigned int case_index,
                           const char *mode)
{
    size_t i;

    for (i = 0; i < length; ++i) {
        if (expected[i] != actual[i]) {
            fprintf(stderr,
                    "[FAIL] case %u (%s): byte %zu differs "
                    "(oracle=%02x, production=%02x)\n",
                    case_index, mode, i,
                    expected[i], actual[i]);
            return 1;
        }
    }
    return 0;
}

static int run_case(unsigned int case_index)
{
    uint8_t key[16];
    uint8_t iv[16];
    uint8_t oracle_output[MAX_LEN];
    uint8_t production_output[MAX_LEN];
    uint8_t oracle_chunked[MAX_LEN];
    uint8_t production_chunked[MAX_LEN];
    hc128_oracle_ctx oracle;
    hc128_ctx production;
    hc128_oracle_ctx oracle_split;
    hc128_ctx production_split;
    const size_t length = choose_length(case_index);
    size_t offset = 0;

    fill_random(key, sizeof(key));
    fill_random(iv, sizeof(iv));

    if (hc128_oracle_init(&oracle, key, iv) != 0 ||
        hc128_init(&production, key, iv) != HC128_OK) {
        fprintf(stderr, "[FAIL] case %u: initialization failed\n",
                case_index);
        return 1;
    }

    if (length == 0U) {
        if (hc128_oracle_keystream(&oracle, NULL, 0U) != 0 ||
            hc128_keystream(&production, NULL, 0U) != HC128_OK) {
            fprintf(stderr, "[FAIL] case %u: zero-length request failed\n",
                    case_index);
            return 1;
        }
    } else if (hc128_oracle_keystream(&oracle, oracle_output, length) != 0 ||
               hc128_keystream(&production, production_output, length)
                   != HC128_OK) {
        fprintf(stderr, "[FAIL] case %u: stream generation failed\n",
                case_index);
        return 1;
    }

    if (compare_streams(oracle_output, production_output, length,
                        case_index, "one-shot") != 0) {
        return 1;
    }

    /* Reinitialize and request the same stream using varying chunk sizes. */
    if (hc128_oracle_init(&oracle_split, key, iv) != 0 ||
        hc128_init(&production_split, key, iv) != HC128_OK) {
        fprintf(stderr, "[FAIL] case %u: split initialization failed\n",
                case_index);
        return 1;
    }

    while (offset < length) {
        size_t chunk = 1U + (size_t)(next_random() % 257U);

        if (chunk > length - offset) {
            chunk = length - offset;
        }
        if (hc128_oracle_keystream(&oracle_split,
                                   oracle_chunked + offset, chunk) != 0 ||
            hc128_keystream(&production_split,
                            production_chunked + offset, chunk) != HC128_OK) {
            fprintf(stderr,
                    "[FAIL] case %u: chunked generation failed at byte %zu\n",
                    case_index, offset);
            return 1;
        }
        offset += chunk;
    }

    if (compare_streams(oracle_output, oracle_chunked, length,
                        case_index, "oracle chunking") != 0 ||
        compare_streams(production_output, production_chunked, length,
                        case_index, "production chunking") != 0 ||
        compare_streams(oracle_chunked, production_chunked, length,
                        case_index, "chunked differential") != 0) {
        return 1;
    }

    printf("[PASS] case %03u: %5zu bytes (one-shot + chunked)\n",
           case_index + 1U, length);
    return 0;
}

int main(void)
{
    unsigned int i;

    printf("TV09 differential test: cases=%u max_len=%u seed=0x%08x\n",
           CASE_COUNT, MAX_LEN, TV09_SEED);

    for (i = 0; i < CASE_COUNT; ++i) {
        if (run_case(i) != 0) {
            fprintf(stderr, "TV09 differential test stopped at case %u\n",
                    i + 1U);
            return 1;
        }
    }

    printf("PASS: all %u TV09 differential cases\n", CASE_COUNT);
    return 0;
}
