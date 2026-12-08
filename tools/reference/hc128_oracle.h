#ifndef HC128_ORACLE_H
#define HC128_ORACLE_H

#include <stddef.h>
#include <stdint.h>

/*
 * Independent, byte-oriented HC-128 oracle.
 * This context is deliberately separate from the production hc128_ctx.
 */
typedef struct {
    uint32_t p[512];
    uint32_t q[512];
    uint32_t counter;
    uint32_t word;
    unsigned int byte_pos;
} hc128_oracle_ctx;

int hc128_oracle_init(hc128_oracle_ctx *ctx,
                      const uint8_t key[16],
                      const uint8_t iv[16]);
int hc128_oracle_keystream(hc128_oracle_ctx *ctx, uint8_t *out, size_t len);

#endif
