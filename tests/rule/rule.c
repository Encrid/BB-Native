/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The column rule: for each seed, a generated world and RULE_CALLS generated
** calls of the column copy. The header must fail the check that the model
** gives, and a copy that passes must write count times width bytes, the
** cells of the rows, and no other byte. A failed call prints its seed. The
** rule also fails when less than a quarter of the calls pass the checks.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rows.h"
#include "rule_world.h"

constexpr uint32_t RULE_CALLS = 256;
constexpr uint32_t RULE_ROOM = 256;

/* Gives true when a get wrote the cells, and no byte after them. */
static bool got_cells(const rule_world_t *w, const rule_call_t *c,
    const uint8_t *out)
{
    const bridge_native_column_t *s = &c->s;
    const bridge_header_t *h = (const bridge_header_t *)w->own;
    uint32_t stride = rule_get(w, RULE_STRIDES, s->slot);
    uint32_t base = rule_get(w, RULE_COLUMNS, s->table * h->types + s->slot);
    bool same = true;

    for (uint32_t i = 0; i < s->count; i++)
        same &= !memcmp(out + i * s->width, w->shared + base
            + (s->first + i) * stride + s->field, s->width);
    for (uint32_t k = s->count * s->width; k < RULE_ROOM; k++)
        same &= out[k] == 0xEE;
    return (same);
}

/* Gives true when a set wrote the cells from the bytes, and no other byte. */
static bool set_cells(rule_world_t *w, const rule_call_t *c,
    const rule_build_t *b, const uint8_t *in)
{
    const bridge_native_column_t *s = &c->s;
    const bridge_header_t *h = (const bridge_header_t *)w->own;
    uint32_t stride = rule_get(w, RULE_STRIDES, s->slot);
    uint32_t base = rule_get(w, RULE_COLUMNS, s->table * h->types + s->slot);
    static uint8_t want[RULE_SHARED];

    memcpy(want, w->shared, RULE_SHARED);
    for (uint32_t i = 0; i < s->count; i++)
        memcpy(want + base + (s->first + i) * stride + s->field,
            in + i * s->width, s->width);
    b->copy(&w->api, s, true, (void *)in);
    return (!memcmp(want, w->shared, RULE_SHARED));
}

static uint32_t rule_passed;

static bool call_holds(rule_world_t *w, const rule_build_t *b,
    uint64_t seed, uint32_t i)
{
    rule_call_t c = rule_make_call(w);
    uint32_t want = rule_model(w, &c);
    uint32_t got = b->check(&w->api, &c.s, c.store);
    uint8_t bytes[RULE_ROOM];
    bool copied = true;

    memset(bytes, 0xEE, sizeof(bytes));
    for (uint32_t k = 0; c.store && k < RULE_ROOM; k++)
        bytes[k] = (uint8_t)rule_next(w);
    rule_passed += !want && !got;
    if (!want && !got && c.store)
        copied = set_cells(w, &c, b, bytes);
    else if (!want && !got)
        b->copy(&w->api, &c.s, false, bytes);
    if (!want && !got && !c.store)
        copied = got_cells(w, &c, bytes);
    if (want != got || !copied)
        printf("seed %llu call %u: slot %u, table %u, first %u, count %u, "
            "field %u, width %u, %s: the model gives check %u, the header "
            "gives check %u%s\n", (unsigned long long)seed, i, c.s.slot,
            c.s.table, c.s.first, c.s.count, c.s.field, c.s.width,
            c.store ? "set" : "get", want, got,
            copied ? "" : ", and the copy wrote other bytes");
    return (want == got && copied);
}

/*
** A row gives a seed: S runs the header as it is, S-wide the header with a
** sum of 32 bits, S-order the header that checks the write grant first,
** S-kind the header without the check of the kind, S-stride the header
** that sets each row at the first row, and S-column the header without the
** check that the table has a column of the type.
*/
static int run(int argc, char **argv)
{
    static rule_world_t w;
    char *end = nullptr;
    uint64_t seed = argc > 1 ? strtoull(argv[1], &end, 10) : 0;
    const rule_build_t *b = !end || !*end ? &RULE_WHOLE
        : !strcmp(end, "-wide") ? &RULE_WIDE
        : !strcmp(end, "-order") ? &RULE_ORDER
        : !strcmp(end, "-kind") ? &RULE_KIND
        : !strcmp(end, "-stride") ? &RULE_STRIDE
        : !strcmp(end, "-column") ? &RULE_COLUMN : nullptr;
    uint32_t held = 0;

    if (!seed || !b)
        return (printf("FAIL: give a seed, then a cut or none\n"), 1);
    rule_make_world(&w, seed);
    rule_passed = 0;
    for (uint32_t i = 0; i < RULE_CALLS; i++)
        held += call_holds(&w, b, seed, i);
    printf("the column rule %s for seed %llu: %u calls, %u passed\n",
        held == RULE_CALLS && rule_passed * 4 >= RULE_CALLS ? "held"
        : "failed", (unsigned long long)seed, RULE_CALLS, rule_passed);
    return (0);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    return (argc > 1 ? run(argc, argv) : rows_run(run));
}
