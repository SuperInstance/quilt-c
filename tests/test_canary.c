/* tests/test_canary.c -- the canary 0xe435d91d6d92a1d8, computed. */
#include "quilt/canary.h"

#include <stdio.h>

static int passed = 0, failed = 0;
#define CHECK(cond, msg) do { \
    if (cond) { passed++; printf("  PASS %s\n", msg); } \
    else      { failed++; printf("  FAIL %s\n", msg); } \
} while (0)

int main(void)
{
    int16_t dials[16];
    for (int i = 0; i < 16; i++) dials[i] = (int16_t)(i + 1);
    uint64_t nb[3] = {2, 3, 4};

    printf("== canary ==\n");
    CHECK(quilt_cell_hash(1, 1, dials, nb, 3) == 0xe435d91d6d92a1d8ULL,
          "canary cell hashes to 0xe435d91d6d92a1d8");
    CHECK(quilt_cell_hash(2, 1, dials, nb, 3) != 0xe435d91d6d92a1d8ULL,
          "type byte is hashed");
    CHECK(quilt_cell_hash(1, 1, dials, nb, 2) != 0xe435d91d6d92a1d8ULL,
          "neighbours are hashed");
    /* negative dials go in as two's complement; value from an
     * independent Python implementation */
    dials[0] = -1;
    CHECK(quilt_cell_hash(1, 1, dials, nb, 3) == 0x417db0f69470ea87ULL,
          "negative dial hashes as two's complement");

    printf("\n%d passed, %d failed\n", passed, failed);
    return failed ? 1 : 0;
}
