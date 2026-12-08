#include "hc128.h"

#include <stdio.h>
#include <string.h>

#define CHECK(name, condition)                         \
    do {                                               \
        if (!(condition)) {                            \
            fprintf(stderr, "[FAIL] %s\n", name);   \
            return 1;                                  \
        }                                              \
        printf("[PASS] %s\n", name);                \
    } while (0)

static void fill_context(hc128_ctx *ctx)
{
    memset(ctx, 0xA5, sizeof(*ctx));
}

int main(void)
{
    hc128_ctx ctx;
    hc128_ctx before;
    uint8_t output = 0x5A;

    CHECK("NULL context with len = 0 is rejected",
          hc128_keystream(NULL, NULL, 0) == HC128_ERR_ARGUMENT);

    CHECK("NULL context with positive length is rejected",
          hc128_keystream(NULL, &output, 1) == HC128_ERR_ARGUMENT);

    fill_context(&ctx);
    before = ctx;

    CHECK("len = 0 accepts NULL output",
          hc128_keystream(&ctx, NULL, 0) == HC128_OK);

    CHECK("len = 0 does not change context",
          memcmp(&ctx, &before, sizeof(ctx)) == 0);

    output = 0x5A;
    CHECK("len = 0 accepts a valid output pointer",
          hc128_keystream(&ctx, &output, 0) == HC128_OK);

    CHECK("len = 0 does not write output",
          output == 0x5A);

    CHECK("len = 0 with output pointer does not change context",
          memcmp(&ctx, &before, sizeof(ctx)) == 0);

    fill_context(&ctx);
    before = ctx;

    CHECK("positive length rejects NULL output",
          hc128_keystream(&ctx, NULL, 1) == HC128_ERR_ARGUMENT);

    CHECK("invalid output does not change context",
          memcmp(&ctx, &before, sizeof(ctx)) == 0);

    puts("All TV09 API argument tests passed.");
    return 0;
}
