/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rule_world.h"

rule_fault_t rule_fault;

static void rule_fail(const bridge_api_t *api, uint32_t check)
{
    (void)api;
    rule_fault.check = check;
    longjmp(rule_fault.back, 1);
}

/* Gives the next number of splitmix64, cut to 32 bits. */
uint32_t rule_next(rule_world_t *w)
{
    uint64_t z = (w->state += 0x9E37'79B9'7F4A'7C15u);

    z = (z ^ (z >> 30)) * 0xBF58'476D'1CE4'E5B9u;
    z = (z ^ (z >> 27)) * 0x94D0'49BB'1331'11EBu;
    return ((uint32_t)((z ^ (z >> 31)) >> 32));
}

uint32_t rule_get(const rule_world_t *w, uint32_t list, uint32_t i)
{
    uint32_t v;

    memcpy(&v, (list == RULE_ROWS ? w->shared : w->own) + list + 4u * i,
        sizeof(v));
    return (v);
}

static void put(uint8_t *memory, uint32_t list, uint32_t i, uint32_t v)
{
    memcpy(memory + list + 4u * i, &v, sizeof(v));
}

/*
** Places the cells of each table: 3 columns of 4 have cells, and the rest
** have the column base 0, as a column of no table.
*/
static void place_cells(rule_world_t *w, const bridge_header_t *h)
{
    uint32_t at = RULE_CELLS;
    bool has;

    for (uint32_t t = 0; t < h->tables; t++) {
        for (uint32_t s = 0; s < h->types; s++) {
            has = rule_next(w) % 4 != 0;
            put(w->own, RULE_COLUMNS, t * h->types + s, has ? at : 0);
            at += has ? rule_get(w, RULE_ROWS, t)
                * rule_get(w, RULE_STRIDES, s) : 0;
        }
    }
    for (uint32_t k = RULE_CELLS; k < RULE_SHARED; k++)
        w->shared[k] = (uint8_t)rule_next(w);
}

/*
** Makes the world of a seed: 1 to 4 types with a stride of 4 to 16 bytes,
** and 1 to 3 tables of 0 to 8 rows.
*/
void rule_make_world(rule_world_t *w, uint64_t seed)
{
    bridge_header_t *h = (bridge_header_t *)w->own;

    memset(w, 0, sizeof(*w));
    w->state = seed;
    w->api.fail = rule_fail;
    w->api.private_base = w->own;
    w->api.shared_base = w->shared;
    h->types = 1 + rule_next(w) % 4;
    h->tables = 1 + rule_next(w) % 3;
    h->column_base = RULE_COLUMNS;
    h->stride = RULE_STRIDES;
    h->write = RULE_WRITES;
    h->rows = RULE_ROWS;
    for (uint32_t s = 0; s < h->types; s++)
        put(w->own, RULE_STRIDES, s, 4 * (1 + rule_next(w) % 4));
    for (uint32_t t = 0; t < h->tables; t++)
        put(w->shared, RULE_ROWS, t, rule_next(w) % 9);
    place_cells(w, h);
}

/* Gives one of the values near the rows or near the end of 32 bits. */
static uint32_t pick(rule_world_t *w, uint32_t rows)
{
    const uint32_t values[7] = { 0, 1, rows - 1, rows, rows + 1, UINT32_MAX,
        UINT32_MAX - 1 };

    return (values[rule_next(w) % 7]);
}

/* Gives a field in the stride, at its end, past it, or near 2 to the 32. */
static uint32_t pick_field(rule_world_t *w, uint32_t stride)
{
    const uint32_t fields[6] = { 0, 4, stride - 4, stride, UINT32_MAX - 3,
        rule_next(w) % 24 };

    return (fields[rule_next(w) % 6]);
}

/* Gives a width of 4 or 8 bytes, the stride, or 1 to 16 bytes. */
static uint32_t pick_width(rule_world_t *w, uint32_t stride)
{
    const uint32_t widths[4] = { 4, 8, stride, 1 + rule_next(w) % 16 };

    return (widths[rule_next(w) % 4]);
}

/*
** Makes a call, in a system with an access of none, read or write for each
** type or out of a system, and with a write grant or none for each type: a
** slot or the slot past the last, a table or the table past the last, a
** field and a width in or past the stride, and a first row and a count near
** the rows or near 2 to the 32.
*/
rule_call_t rule_make_call(rule_world_t *w)
{
    bridge_header_t *h = (bridge_header_t *)w->own;
    rule_call_t c = {};
    uint32_t stride;
    uint32_t rows;

    h->access = rule_next(w) % 2 ? RULE_ACCESS : 0;
    for (uint32_t k = 0; k < h->types; k++) {
        put(w->own, RULE_WRITES, k, rule_next(w) % 2);
        w->own[RULE_ACCESS + k] = (uint8_t)(rule_next(w) % 3);
    }
    c.s.slot = rule_next(w) % (h->types + 1);
    c.s.table = rule_next(w) % (h->tables + 1);
    c.store = rule_next(w) % 2 != 0;
    stride = c.s.slot < h->types ? rule_get(w, RULE_STRIDES, c.s.slot) : 4;
    rows = c.s.table < h->tables ? rule_get(w, RULE_ROWS, c.s.table) : 0;
    c.s.field = pick_field(w, stride);
    c.s.width = pick_width(w, stride);
    c.s.first = pick(w, rows);
    c.s.count = pick(w, rows);
    return (c);
}

/*
** The model of the checks, in their order: the slot, the access of the
** system, the write grant, the field, the table, the column and the rows,
** with first + count in 64 bits. Gives 0 when the call passes.
*/
uint32_t rule_model(const rule_world_t *w, const rule_call_t *c)
{
    const bridge_header_t *h = (const bridge_header_t *)w->own;
    const bridge_native_column_t *s = &c->s;

    if (s->slot >= h->types)
        return (BRIDGE_NATIVE_CHECK_SLOT);
    if (h->access && w->own[h->access + s->slot]
        < (c->store ? BRIDGE_WRITE : BRIDGE_READ))
        return (BRIDGE_NATIVE_CHECK_ACCESS);
    if (c->store && !rule_get(w, RULE_WRITES, s->slot))
        return (BRIDGE_NATIVE_CHECK_WRITE);
    if ((uint64_t)s->field + s->width > rule_get(w, RULE_STRIDES, s->slot))
        return (BRIDGE_NATIVE_CHECK_FIELD);
    if (s->table >= h->tables)
        return (BRIDGE_NATIVE_CHECK_TABLE);
    if (!rule_get(w, RULE_COLUMNS, s->table * h->types + s->slot))
        return (BRIDGE_NATIVE_CHECK_COLUMN);
    if ((uint64_t)s->first + s->count > rule_get(w, RULE_ROWS, s->table))
        return (BRIDGE_NATIVE_CHECK_ROW);
    return (0);
}
