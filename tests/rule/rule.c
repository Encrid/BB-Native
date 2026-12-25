/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The column rule: for each seed of the file {seeds}, a generated world and
** RULE_CALLS generated calls of the column copy. The header must fail the check that the model
** gives, and a copy that passes must write count times width bytes, the
** cells of the rows, and no other byte. A failed call prints its seed. The
** rule also fails when less than a quarter of the calls of a seed pass the
** checks, and when the seeds reach no call of a check or of a kind of pass.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rows.h"
#include "rule_world.h"
#include "seeds.h"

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
static seeds_t seeds;

/* The kinds of call: each check, and 3 kinds of pass. */
static const uint32_t RULE_CHECKS[] = {
    BRIDGE_NATIVE_CHECK_SLOT, BRIDGE_NATIVE_CHECK_ACCESS,
    BRIDGE_NATIVE_CHECK_WRITE, BRIDGE_NATIVE_CHECK_FIELD,
    BRIDGE_NATIVE_CHECK_TABLE, BRIDGE_NATIVE_CHECK_COLUMN,
    BRIDGE_NATIVE_CHECK_ROW
};
constexpr uint32_t RULE_REACH = sizeof(RULE_CHECKS) / sizeof(*RULE_CHECKS) + 3;
static const char *const RULE_REACH_NAMES[RULE_REACH] = {
    "the check of the slot", "the check of the access",
    "the check of the write grant", "the check of the field",
    "the check of the table", "the check of the column",
    "the check of the rows", "a passed get", "a passed set",
    "a passed span to the last row"
};
static uint32_t rule_reach[RULE_REACH];

/* Counts the kind of a call. */
static void rule_count(const rule_world_t *w, const rule_call_t *c,
    uint32_t want)
{
    constexpr uint32_t checks = RULE_REACH - 3;

    for (uint32_t k = 0; k < checks; k++)
        rule_reach[k] += want == RULE_CHECKS[k];
    rule_reach[checks] += !want && !c->store;
    rule_reach[checks + 1] += !want && c->store;
    rule_reach[checks + 2] += !want && (uint64_t)c->s.first + c->s.count
        == rule_get(w, RULE_ROWS, c->s.table);
}

/* Prints each kind of call that the seeds did not reach. Gives the count. */
static uint32_t rule_missed(void)
{
    uint32_t count = 0;

    for (uint32_t k = 0; k < RULE_REACH; k++)
        if (!rule_reach[k]) {
            printf("the column rule reached no call of %s\n",
                RULE_REACH_NAMES[k]);
            count++;
        }
    if (!count)
        printf("the column rule reached each kind of call\n");
    return (count);
}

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
    rule_count(w, &c, want);
    if (!want && !got && c.store)
        copied = set_cells(w, &c, b, bytes);
    else if (!want && !got)
        b->copy(&w->api, &c.s, false, bytes);
    if (!want && !got && !c.store)
        copied = got_cells(w, &c, bytes);
    if (want != got || !copied)
        printf("seed %llu: call %u: slot %u, table %u, first %u, count %u, "
            "field %u, width %u, %s: the model gives check %u, the header "
            "gives check %u%s\n", (unsigned long long)seed, i, c.s.slot,
            c.s.table, c.s.first, c.s.count, c.s.field, c.s.width,
            c.store ? "set" : "get", want, got,
            copied ? "" : ", and the copy wrote other bytes");
    return (want == got && copied);
}

/*
** Gives true when the calls of a seed hold, and a quarter of them pass. The
** seed stops at its first failed call, which prints the only line of it.
*/
static bool seed_holds(const rule_build_t *b, uint64_t seed)
{
    static rule_world_t w;
    uint32_t held = 0;

    rule_make_world(&w, seed);
    rule_passed = 0;
    for (uint32_t i = 0; i < RULE_CALLS && held == i; i++)
        held += call_holds(&w, b, seed, i);
    if (held == RULE_CALLS && rule_passed * 4 < RULE_CALLS)
        printf("seed %llu: %u of %u calls passed, and the rule needs a "
            "quarter\n", (unsigned long long)seed, rule_passed, RULE_CALLS);
    return (held == RULE_CALLS && rule_passed * 4 >= RULE_CALLS);
}

/*
** A row gives a build: whole runs the header as it is, wide the header with
** a sum of 32 bits, order the header that checks the write grant first, kind
** the header without the check of the kind, stride the header that sets each
** row at the first row, column the header without the check that the table
** has a column of the type, field the header with a sum of 32 bits for the
** field and the width, table the header without the check of the table, and
** row the header that refuses a span that ends at the last row. Each seed runs
** for the whole build, and a cut stops at its first failed one.
*/
static int run(int argc, char **argv)
{
    static const rule_build_t *const builds[] = {
        &RULE_WHOLE, &RULE_WIDE, &RULE_ORDER, &RULE_KIND, &RULE_STRIDE,
        &RULE_COLUMN, &RULE_FIELD, &RULE_TABLE, &RULE_ROW
    };
    static const char *const names[] = {
        "whole", "wide", "order", "kind", "stride", "column", "field", "table",
        "row"
    };
    const rule_build_t *b = nullptr;
    uint32_t held = 0;
    bool whole;

    for (uint32_t k = 0; argc > 1 && k < sizeof(names) / sizeof(*names); k++)
        if (!strcmp(argv[1], names[k]))
            b = builds[k];
    if (!b)
        return (printf("FAIL: give the name of a build\n"), 1);
    whole = b == &RULE_WHOLE;
    memset(rule_reach, 0, sizeof(rule_reach));
    for (uint32_t k = 0; k < seeds.count && (whole || held == k); k++)
        held += seed_holds(b, seeds.at[k]);
    if (whole && rule_missed())
        held = 0;
    printf("the column rule %s for the %s build: %u seeds hold of %u\n",
        held == seeds.count ? "held" : "failed", argv[1], held, seeds.count);
    return (held == seeds.count ? 0 : 1);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc < 2 || !seeds_read(&seeds, argv[1]))
        return (printf("FAIL: give the file of the seeds, then a build or "
            "none\n"), 1);
    return (argc > 2 ? run(argc - 1, argv + 1) : rows_run(run));
}
