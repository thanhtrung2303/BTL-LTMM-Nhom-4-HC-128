#include "hc128_oracle.h"

#include <stddef.h>
#include <stdint.h>

#define HC128_MASK 0x1ffu
#define HC128_COUNTER_MASK 0x3ffu

static uint32_t load32_le(const uint8_t *p)
{
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static uint32_t rotr32(uint32_t x, unsigned int n)
{
    return (x >> n) | (x << (32u - n));
}

static uint32_t rotl32(uint32_t x, unsigned int n)
{
    return (x << n) | (x >> (32u - n));
}

static uint32_t sigma0(uint32_t x)
{
    return rotr32(x, 7) ^ rotr32(x, 18) ^ (x >> 3);
}

static uint32_t sigma1(uint32_t x)
{
    return rotr32(x, 17) ^ rotr32(x, 19) ^ (x >> 10);
}

static uint32_t feedback_p(uint32_t x, uint32_t y, uint32_t z)
{
    return (rotr32(x, 10) ^ rotr32(z, 23)) + rotr32(y, 8);
}

static uint32_t feedback_q(uint32_t x, uint32_t y, uint32_t z)
{
    return (rotl32(x, 10) ^ rotl32(z, 23)) + rotl32(y, 8);
}

static uint32_t select_q(const hc128_oracle_ctx *ctx, uint32_t x)
{
    const uint32_t a = x & 0xffu;
    const uint32_t c = (x >> 16) & 0xffu;

    return ctx->q[a] + ctx->q[256u + c];
}

static uint32_t select_p(const hc128_oracle_ctx *ctx, uint32_t x)
{
    const uint32_t a = x & 0xffu;
    const uint32_t c = (x >> 16) & 0xffu;

    return ctx->p[a] + ctx->p[256u + c];
}

/* During warm-up, the output word replaces the active table element. */
static void oracle_warmup_step(hc128_oracle_ctx *ctx)
{
    const uint32_t j = ctx->counter & HC128_MASK;
    const uint32_t j3 = (j - 3u) & HC128_MASK;
    const uint32_t j10 = (j - 10u) & HC128_MASK;
    const uint32_t j12 = (j - 12u) & HC128_MASK;
    const uint32_t j511 = (j - 511u) & HC128_MASK;

    if (ctx->counter < 512u) {
        ctx->p[j] += feedback_p(ctx->p[j3], ctx->p[j10], ctx->p[j511]);
        ctx->p[j] = select_q(ctx, ctx->p[j12]) ^ ctx->p[j];
    } else {
        ctx->q[j] += feedback_q(ctx->q[j3], ctx->q[j10], ctx->q[j511]);
        ctx->q[j] = select_p(ctx, ctx->q[j12]) ^ ctx->q[j];
    }
    ctx->counter = (ctx->counter + 1u) & HC128_COUNTER_MASK;
}

static uint32_t oracle_next_word(hc128_oracle_ctx *ctx)
{
    const uint32_t j = ctx->counter & HC128_MASK;
    const uint32_t j3 = (j - 3u) & HC128_MASK;
    const uint32_t j10 = (j - 10u) & HC128_MASK;
    const uint32_t j12 = (j - 12u) & HC128_MASK;
    const uint32_t j511 = (j - 511u) & HC128_MASK;
    uint32_t result;

    if (ctx->counter < 512u) {
        ctx->p[j] += feedback_p(ctx->p[j3], ctx->p[j10], ctx->p[j511]);
        result = select_q(ctx, ctx->p[j12]) ^ ctx->p[j];
    } else {
        ctx->q[j] += feedback_q(ctx->q[j3], ctx->q[j10], ctx->q[j511]);
        result = select_p(ctx, ctx->q[j12]) ^ ctx->q[j];
    }
    ctx->counter = (ctx->counter + 1u) & HC128_COUNTER_MASK;
    return result;
}

int hc128_oracle_init(hc128_oracle_ctx *ctx,
                      const uint8_t key[16],
                      const uint8_t iv[16])
{
    uint32_t w[1280];
    size_t i;

    if (ctx == NULL || key == NULL || iv == NULL) {
        return 1;
    }

    for (i = 0; i < 4; ++i) {
        w[i] = load32_le(key + 4u * i);
        w[i + 4u] = w[i];
        w[i + 8u] = load32_le(iv + 4u * i);
        w[i + 12u] = w[i + 8u];
    }
    for (i = 16; i < 1280; ++i) {
        w[i] = sigma1(w[i - 2]) + w[i - 7] +
               sigma0(w[i - 15]) + w[i - 16] + (uint32_t)i;
    }
    for (i = 0; i < 512; ++i) {
        ctx->p[i] = w[i + 256];
        ctx->q[i] = w[i + 768];
    }

    ctx->counter = 0;
    ctx->word = 0;
    ctx->byte_pos = 4;
    for (i = 0; i < 1024; ++i) {
        oracle_warmup_step(ctx);
    }
    return 0;
}

int hc128_oracle_keystream(hc128_oracle_ctx *ctx, uint8_t *out, size_t len)
{
    size_t i;

    if (ctx == NULL || (out == NULL && len != 0)) {
        return 1;
    }
    for (i = 0; i < len; ++i) {
        if (ctx->byte_pos == 4u) {
            ctx->word = oracle_next_word(ctx);
            ctx->byte_pos = 0;
        }
        out[i] = (uint8_t)(ctx->word >> (8u * ctx->byte_pos));
        ++ctx->byte_pos;
    }
    return 0;
}
