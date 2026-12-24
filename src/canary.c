/* The shared cell hash. Bytes are fed one at a time, low byte first, so the
 * result does not depend on the byte order of the machine. */
#include "quilt/canary.h"

static uint64_t mix_le(uint64_t h, uint64_t v, int bytes)
{
    for (int i = 0; i < bytes; i++) {
        h ^= (uint8_t)(v >> (8 * i));
        h *= 0x100000001b3ULL;
    }
    return h;
}

uint64_t quilt_cell_hash(uint8_t type, uint64_t id, const int16_t dials[16],
                         const uint64_t *neighbors, size_t n_neighbors)
{
    uint64_t h = 0xcbf29ce484222325ULL;
    h = mix_le(h, type, 1);
    h = mix_le(h, id, 8);
    for (int i = 0; i < 16; i++) h = mix_le(h, (uint16_t)dials[i], 2);
    for (size_t i = 0; i < n_neighbors; i++) h = mix_le(h, neighbors[i], 8);
    return h;
}
