/* quilt/canary.h -- the shared cell hash.
 *
 * FNV-1a 64 over  type(1) || id(8 LE) || dials(16 x 2 LE) || neighbors(8*N LE).
 * The canary cell (type 1, id 1, dials 1..16, neighbours 2,3,4) gives
 * 0xe435d91d6d92a1d8, the value worker.js in quilt-live-canon computes. */
#ifndef QUILT_CANARY_H
#define QUILT_CANARY_H

#include <stddef.h>
#include <stdint.h>

uint64_t quilt_cell_hash(uint8_t type, uint64_t id, const int16_t dials[16],
                         const uint64_t *neighbors, size_t n_neighbors);

#endif /* QUILT_CANARY_H */
