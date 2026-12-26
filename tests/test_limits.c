/* Sizes, limits and round trips: things that must not overflow or be lost. */
#include "quilt/cell.h"
#include "quilt/quf.h"
#include "quilt/time.h"
#include "quilt/world.h"
#include "quilt/crdt.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int failures, total;
#define CHECK(cond, msg) do { total++; if (!(cond)) { failures++; printf("  FAIL %s\n", msg); } } while (0)

static quilt_value_t sum(const quilt_value_t *in, size_t n, void *user)
{
    (void)in; (void)user;
    return quilt_v_int((int64_t)n);
}

static void dials(void)
{
    quilt_quf_dial_row_t row;
    quilt_value_t back, v;
    uint64_t seed = 5;
    for (int k = 0; k < 2000; k++) {
        seed = seed * 6364136223846793005ULL + 1;
        v = quilt_v_int((int32_t)(seed >> 32));
        CHECK(quilt_quf_dial_from_value(&row, &v) == 0, "int32 fits");
        quilt_quf_dial_to_value(&row, &back);
        CHECK(back.u.i == v.u.i, "int round trip");
        v = quilt_v_float((double)(int32_t)(seed >> 32) / 2147483648.0);
        CHECK(quilt_quf_dial_from_value(&row, &v) == 0, "float fits");
        quilt_quf_dial_to_value(&row, &back);
        CHECK(fabs(back.u.f - v.u.f) <= 1.0 / 32768.0, "float within one step");
    }
    v = quilt_v_float(1.0);
    quilt_quf_dial_from_value(&row, &v);
    quilt_quf_dial_to_value(&row, &back);
    CHECK(back.u.f > 0.999, "1.0 stays positive");
    v = quilt_v_int((int64_t)1 << 40);
    CHECK(quilt_quf_dial_from_value(&row, &v) != 0, "int64 is refused");
    v = quilt_v_float(NAN);
    CHECK(quilt_quf_dial_from_value(&row, &v) != 0, "NaN is refused");
    v = quilt_v_float(2.0);
    CHECK(quilt_quf_dial_from_value(&row, &v) != 0, "2.0 is refused");
    v = quilt_v_str("x");
    CHECK(quilt_quf_dial_from_value(&row, &v) != 0, "a string is refused");
}

static void quf_header(void)
{
    static uint8_t buf[4096];
    quilt_quf_t w, r;
    quilt_quf_init(&w, 2, 1, 7, 8);
    w.buf = buf;
    w.buf_cap = sizeof buf;
    CHECK(quilt_quf_serialize(&w) == 0, "serialize");
    CHECK(quilt_quf_deserialize(&r, buf, w.buf_len) == 0, "load");
    CHECK(r.route_count == 7, "route_count restored");
    /* A section whose offset + size wraps round must be refused. */
    for (size_t at = 0; at + 9 < w.buf_len; at++) {
        if (memcmp(buf + at, "dials", 5) == 0) {
            uint64_t off = UINT64_MAX - 63, size = 64;
            memcpy(buf + at + 9, &off, 8);
            memcpy(buf + at + 17, &size, 8);
            break;
        }
    }
    CHECK(quilt_quf_deserialize(&r, buf, w.buf_len) != 0, "wrapping section refused");
}

static void too_many_inputs(void)
{
    static quilt_cell_t cells[2];
    static const char *reads[65];
    quilt_engine_t e;
    quilt_engine_init(&e, cells, 2);
    quilt_bind(&e, "a", quilt_v_int(1));
    quilt_bind(&e, "s", quilt_v_int(0));
    for (int i = 0; i < 65; i++) reads[i] = "a";
    cells[1].eval = sum;
    cells[1].reads = reads;
    cells[1].n_reads = 65;
    CHECK(quilt_effect(&e, "s") != 0, "65 inputs are refused, not cut to 64");
    quilt_engine_free(&e);
    CHECK(quilt_engine_init(&e, cells, (size_t)-1 / 4) != 0, "huge capacity refused");
}

static void time_sizes(void)
{
    static double data[600];
    double out[64];
    quilt_time_cell_t c;
    quilt_time_cell_init(&c);
    CHECK(quilt_time_bind_past_only_covariate(&c, data, 0, 500) == 0, "empty covariate");
    CHECK(quilt_time_bind_past_only_covariate(&c, data, 500, 1) == 0, "then a real one");
    CHECK(quilt_time_bind_context(&c, data, (size_t)-1 / 2, 4) != 0, "overflowing size");
    CHECK(quilt_time_bind_context(&c, data, 4, 1) == 0, "context");
    quilt_time_set_horizon(&c, 2);
    CHECK(quilt_time_forecast(&c) == 0, "forecast");
    quilt_time_set_horizon(&c, 64);
    CHECK(quilt_time_read_point(&c, 0, out, 64) != 0, "old forecast is not read past its end");
    quilt_time_set_horizon(&c, (size_t)-1 / 2);
    CHECK(quilt_time_forecast(&c) != 0, "overflowing horizon");
    quilt_time_cell_free(&c);
}

static void full_set(void)
{
    static quilt_or_set_t a, b;
    char name[16];
    quilt_or_set_init(&a);
    quilt_or_set_init(&b);
    for (int i = 0; i < QUILT_OR_SET_MAX; i++) {
        snprintf(name, sizeof name, "a%d", i);
        quilt_or_set_add(&a, name);
    }
    quilt_or_set_add(&b, "extra");
    CHECK(quilt_or_set_merge(&a, &b) != 0, "a merge that drops an element says so");
    quilt_or_set_free(&a);
    quilt_or_set_free(&b);
}

int main(void)
{
    dials();
    quf_header();
    too_many_inputs();
    time_sizes();
    full_set();
    printf("test_limits: %d passed, %d failed\n", total - failures, failures);
    return failures != 0;
}
