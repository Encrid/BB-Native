/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Tests 2 rules with generated inputs. The seeds 1 to RULE_SEEDS each make
** RULE_PUTS inputs. A failed input writes its seed, its index and the input.
**
** The header rule: the backend refuses a private memory shorter than its
** header, with a message. Else it gives the result that BB-Wasm gives for the
** same header: it makes the instance, or it refuses with the same text.
**
** The slice rule: with a header of 148 or 152 bytes, a call walks the count of
** rows that BB-Wasm gives for the same slice and count of slices.
**
** The references copy the code of BB-Wasm v0.21.0: src/wasm_header.c, lines
** 35 to 55, and include/bridge_wasm_slice.h, lines 11 to 42. Each false
** cuts the code under test, not the reference: rules-header-longer runs the
** backend bridge_native_longer, with no check of the length of the private
** memory, and rules-slice-unbound runs nslice_rows_unbound, whose read of the
** slice has no bound. Both must fail.
*/
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "bridge_abi.h"
#include "direct.h"

constexpr uint32_t RULE_SEEDS = 64;
constexpr uint32_t RULE_PUTS = 16;
constexpr uint32_t RULE_ROWS = 10;
constexpr uint32_t RULE_ROOM = 256;
constexpr uint32_t RULE_OLD = 136;

typedef struct {
    const backend_api_t *api;
    backend_t *be;
    backend_module_t *m;
} rule_run_t;

typedef struct {
    uint64_t state;
    uint32_t seed;
    uint32_t put;
} rule_gen_t;

typedef struct {
    alignas(8) uint8_t own[RULE_ROOM];
    uint32_t len;
    uint32_t given;
    char text[sizeof(((backend_err_t *)nullptr)->text)];
} rule_put_t;

static const uint32_t RULE_SIZES[] = {
    sizeof(bridge_header_t), BRIDGE_HEADER_SPLIT, RULE_OLD, 0, 147, 149, 151,
    153
};

static const uint32_t RULE_LENS[] = {
    0, 4, 147, sizeof(bridge_header_t), 149, 151, BRIDGE_HEADER_SPLIT,
    RULE_ROOM
};

static const uint32_t RULE_COUNTS[] = { 0, 1, 2, 3, 8, UINT16_MAX };

/* The kinds of input that the header rule must reach over its seeds. */
static const char *const RULE_REACH_NAMES[] = {
    "no private memory", "a header of 148 bytes made",
    "a header of 152 bytes made", "a private memory shorter than 148 bytes",
    "a private memory of 148 to 151 bytes with a header of 152 bytes",
    "a header of another size"
};

static uint32_t rule_reach[6];

/* Gives the next number of splitmix64. */
static uint64_t rule_next(rule_gen_t *g)
{
    uint64_t z = (g->state += 0x9e3779b97f4a7c15ull);

    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
    return (z ^ (z >> 31));
}

/* Gives one of the values, or the random value for one pick more. */
static uint32_t rule_pick(rule_gen_t *g, const uint32_t *values,
    uint32_t count, uint32_t random)
{
    uint32_t k = (uint32_t)(rule_next(g) % (count + 1u));

    return (k < count ? values[k] : random);
}

static uint32_t rule_size_of(const rule_put_t *put)
{
    uint32_t size;

    memcpy(&size, put->own + offsetof(bridge_header_t, size), sizeof(size));
    return (size);
}

/*
** The header check of BB-Wasm, src/wasm_header.c, lines 35 to 55. A module
** that reads a header imports the private memory, so no private memory is
** refused.
*/
static bool rule_wasm_header(const rule_put_t *put, char *text)
{
    uint32_t size = rule_size_of(put);

    if (!put->given) {
        snprintf(text, sizeof(put->text), "the instance has no private "
            "memory, so it has no header");
        return (false);
    }
    if (size == sizeof(bridge_header_t) || size == BRIDGE_HEADER_SPLIT)
        return (true);
    snprintf(text, sizeof(put->text), "the header has %u bytes, and this "
        "backend knows only a header of %u or %u", size,
        (uint32_t)sizeof(bridge_header_t), BRIDGE_HEADER_SPLIT);
    return (false);
}

/*
** Gives true for an instance, or false and the text of the refusal. BB-Wasm
** has no memory shorter than a header, as a memory holds a page of 64 KiB.
*/
static bool rule_expect(const rule_put_t *put, char *text)
{
    uint32_t needs = BRIDGE_HEADER_SPLIT;

    if (put->len < sizeof(bridge_header_t))
        needs = sizeof(bridge_header_t);
    if (!put->given || (needs == BRIDGE_HEADER_SPLIT
            && rule_size_of(put) != BRIDGE_HEADER_SPLIT)
        || put->len >= needs)
        return (rule_wasm_header(put, text));
    snprintf(text, sizeof(put->text), "the private memory has %u bytes, and "
        "its header needs %u", put->len, needs);
    return (false);
}

static void rule_fill(rule_gen_t *g, rule_put_t *put)
{
    for (uint32_t k = 0; k < RULE_ROOM; k++)
        put->own[k] = (uint8_t)rule_next(g);
    put->len = RULE_ROOM;
    put->given = 1;
    put->text[0] = '\0';
}

/*
** Makes an instance for the input, and keeps the text of a refusal in it.
** With rows, it calls init and rows, and gives the count of rows in rows.
** Gives true if the backend made the instance.
*/
static bool rule_create(const rule_run_t *r, rule_put_t *put, int32_t *rows)
{
    backend_err_t err = {};
    backend_memory_import_t memory = { "bridge", BRIDGE_PRIVATE,
        r->api->memory_adopt(r->be, put->own, put->len, &err) };
    backend_instance_t *i = memory.memory
        ? r->api->instance_create(r->m, &memory, put->given, &err) : nullptr;
    backend_func_t *init = i && rows
        ? r->api->instance_get_func(i, "init", &err) : nullptr;
    backend_func_t *f = init ? r->api->instance_get_func(i, "rows", &err)
        : nullptr;
    int32_t status = -1;
    bool made = i;

    if (f && !r->api->call(init, &status, &err) && !status)
        r->api->call(f, rows, &err);
    if (i)
        r->api->instance_destroy(i);
    if (memory.memory)
        r->api->memory_release(memory.memory);
    memcpy(put->text, err.text, sizeof(put->text));
    return (made);
}

static void rule_make_header(rule_gen_t *g, rule_put_t *put)
{
    uint32_t size;

    rule_fill(g, put);
    size = rule_pick(g, RULE_SIZES, sizeof(RULE_SIZES) / sizeof(*RULE_SIZES),
        rule_size_of(put));
    memcpy(put->own + offsetof(bridge_header_t, size), &size, sizeof(size));
    put->len = rule_pick(g, RULE_LENS, sizeof(RULE_LENS) / sizeof(*RULE_LENS),
        (uint32_t)(rule_next(g) % (RULE_ROOM + 1u)));
    put->given = rule_next(g) % 16u ? 1 : 0;
}

static bool rule_header_holds(const rule_run_t *r, rule_gen_t *g)
{
    rule_put_t put;
    char want[sizeof(put.text)];
    bool made;
    bool expect;

    rule_make_header(g, &put);
    made = rule_create(r, &put, nullptr);
    expect = rule_expect(&put, want);
    if (!put.given)
        rule_reach[0]++;
    else if (expect)
        rule_reach[rule_size_of(&put) == BRIDGE_HEADER_SPLIT ? 2 : 1]++;
    else if (!strncmp(want, "the private memory has", 22))
        rule_reach[put.len < sizeof(bridge_header_t) ? 3 : 4]++;
    else
        rule_reach[5]++;
    if (expect == made && (made || !strcmp(put.text, want)))
        return (true);
    printf("seed %u, input %u: a private memory of %u bytes, given %u, with a "
        "header size of %u: the backend gives '%s', BB-Wasm gives '%s'\n",
        g->seed, g->put, put.len, put.given, rule_size_of(&put),
        made ? "made" : put.text, expect ? "made" : want);
    return (false);
}

/*
** The slice read of BB-Wasm, include/bridge_wasm_slice.h, lines 11 to 42:
** the count of rows of RULE_ROWS that the slice walks.
*/
static int32_t rule_wasm_rows(const rule_put_t *put)
{
    uint32_t packed;
    bridge_slice_t s = { 0, 1 };

    if (rule_size_of(put) == BRIDGE_HEADER_SPLIT) {
        memcpy(&packed, put->own + BRIDGE_SLICE_AT, sizeof(packed));
        s.slice = (uint16_t)packed;
        s.slices = (uint16_t)(packed >> 16);
    }
    if (!s.slices || s.slice >= s.slices)
        return (0);
    return ((int32_t)((uint32_t)((uint64_t)RULE_ROWS * (s.slice + 1u)
        / s.slices) - (uint32_t)((uint64_t)RULE_ROWS * s.slice / s.slices)));
}

static void rule_make_slice(rule_gen_t *g, rule_put_t *put)
{
    uint32_t size = rule_next(g) % 4u ? BRIDGE_HEADER_SPLIT
        : sizeof(bridge_header_t);
    uint32_t count = rule_pick(g, RULE_COUNTS, sizeof(RULE_COUNTS)
        / sizeof(*RULE_COUNTS), (uint16_t)rule_next(g));
    uint32_t around[] = { 0, 1, count - 1u, count, count + 1u, UINT16_MAX };
    bridge_slice_t s = { (uint16_t)rule_pick(g, around, sizeof(around)
        / sizeof(*around), (uint16_t)rule_next(g)), (uint16_t)count };

    rule_fill(g, put);
    memcpy(put->own + offsetof(bridge_header_t, size), &size, sizeof(size));
    memcpy(put->own + BRIDGE_SLICE_AT, &s, sizeof(s));
}

static bool rule_slice_holds(const rule_run_t *r, rule_gen_t *g)
{
    rule_put_t put;
    int32_t rows = -1;
    int32_t want;
    bridge_slice_t s;

    rule_make_slice(g, &put);
    rule_create(r, &put, &rows);
    want = rule_wasm_rows(&put);
    if (rows == want)
        return (true);
    memcpy(&s, put.own + BRIDGE_SLICE_AT, sizeof(s));
    printf("seed %u, input %u: a header size of %u with slice %u of %u: the "
        "backend walks %d rows, BB-Wasm walks %d\n", g->seed, g->put,
        rule_size_of(&put), s.slice, s.slices, rows, want);
    return (false);
}

/* Runs the inputs of each seed, and gives the count of seeds that hold. */
static uint32_t rule_seeds(const rule_run_t *r,
    bool (*holds)(const rule_run_t *, rule_gen_t *))
{
    uint32_t held = 0;
    bool all;

    for (uint32_t seed = 1; seed <= RULE_SEEDS; seed++) {
        rule_gen_t g = { seed, seed, 0 };

        all = true;
        for (; g.put < RULE_PUTS; g.put++)
            all &= holds(r, &g);
        held += all;
    }
    return (held);
}

static int direct_rule(const backend_api_t *api, backend_t *be,
    const char *mode)
{
    backend_err_t err = {};
    backend_source_t source = { .path = strcmp(mode, "rules-slice-unbound")
        ? NSLICE_ROWS_PATH : NSLICE_ROWS_UNBOUND_PATH };
    rule_run_t r = { api, be, api->module_compile(be, &source, &err) };
    bool header = !strncmp(mode, "rules-header", 12);
    uint32_t held;

    if (!r.m)
        return (printf("FAIL: %s\n", err.text), 1);
    memset(rule_reach, 0, sizeof(rule_reach));
    held = rule_seeds(&r, header ? rule_header_holds : rule_slice_holds);
    api->module_destroy(r.m);
    for (uint32_t k = 0; header && k < 6; k++)
        if (!rule_reach[k]) {
            printf("the header rule reached no input: %s\n",
                RULE_REACH_NAMES[k]);
            held = 0;
        }
    printf("the %s rule: %u seeds hold of %u\n", header ? "header" : "slice",
        held, RULE_SEEDS);
    return (held != RULE_SEEDS);
}

int direct_rules(const backend_api_t *api, backend_t *be, const char *mode)
{
    if (!strncmp(mode, "rules-refusals", 14))
        return (direct_refusals(api, be));
    return (direct_rule(api, be, mode));
}
