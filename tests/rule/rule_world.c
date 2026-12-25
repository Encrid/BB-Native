/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rule_world.h"

rule_fault_t rule_fault;

/* The kinds of storage of a type, a table type at 2 of 6. */
static const uint32_t KINDS[6] = { BRIDGE_TABLE, BRIDGE_TABLE, BRIDGE_TOGGLE,
    BRIDGE_SPARSE_SET, BRIDGE_DIRECT_INDEXED, BRIDGE_SINGLETON };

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

/* Gives true when a type of the slot keeps its cells in the columns. */
static bool in_columns(const rule_world_t *w, uint32_t slot)
{
    uint32_t kind = rule_get(w, RULE_KINDS, slot);

    return (kind == BRIDGE_TABLE || kind == BRIDGE_TOGGLE);
}

/*
** Places the cells of each table, as Bridge does: only a type that keeps its
** cells in the columns has a column. Of those, column 0 of table 0 and 3 of
** 4 others have cells, and the rest have the column base 0. Column 0 of the
** last table has the base 0, so each world has a table without a column of a
** type that keeps its cells in the columns.
*/
static void place_cells(rule_world_t *w, const bridge_header_t *h)
{
    uint32_t at = RULE_CELLS;
    bool has;

    for (uint32_t t = 0; t < h->tables; t++) {
        for (uint32_t s = 0; s < h->types; s++) {
            has = in_columns(w, s) && !(t == h->tables - 1 && s == 0)
                && ((t == 0 && s == 0) || rule_next(w) % 4 != 0);
            put(w->own, RULE_COLUMNS, t * h->types + s, has ? at : 0);
            at += has ? rule_get(w, RULE_ROWS, t)
                * rule_get(w, RULE_STRIDES, s) : 0;
        }
    }
    for (uint32_t k = RULE_CELLS; k < RULE_SHARED; k++)
        w->shared[k] = (uint8_t)rule_next(w);
}

/*
** Makes the world of a seed: 2 to 4 types with a stride of 4 to 16 bytes and
** a kind of storage, and 2 to 3 tables of 0 to 8 rows. Type 0 is a table
** type, and table 0 has 2 to 8 rows, so each world has a span to copy. Type 1
** keeps its cells out of the columns.
*/
void rule_make_world(rule_world_t *w, uint64_t seed)
{
    bridge_header_t *h = (bridge_header_t *)w->own;

    memset(w, 0, sizeof(*w));
    w->state = seed;
    w->api.fail = rule_fail;
    w->api.private_base = w->own;
    w->api.shared_base = w->shared;
    h->types = 2 + rule_next(w) % 3;
    h->tables = 2 + rule_next(w) % 2;
    h->column_base = RULE_COLUMNS;
    h->stride = RULE_STRIDES;
    h->write = RULE_WRITES;
    h->rows = RULE_ROWS;
    h->kind = RULE_KINDS;
    for (uint32_t s = 0; s < h->types; s++) {
        put(w->own, RULE_STRIDES, s, 4 * (1 + rule_next(w) % 4));
        put(w->own, RULE_KINDS, s, s == 0 ? BRIDGE_TABLE
            : s == 1 ? KINDS[3 + rule_next(w) % 3] : KINDS[rule_next(w) % 6]);
    }
    for (uint32_t t = 0; t < h->tables; t++)
        put(w->shared, RULE_ROWS, t, t ? rule_next(w) % 9
            : 2 + rule_next(w) % 7);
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
** Grants the access and the write of the slot of the call, and picks a field
** and a width in the stride.
*/
static void grant(rule_world_t *w, rule_call_t *c, uint32_t stride)
{
    w->own[RULE_ACCESS + c->s.slot] = 2;
    put(w->own, RULE_WRITES, c->s.slot, 1);
    c->s.width = 1 + rule_next(w) % stride;
    c->s.field = rule_next(w) % (stride - c->s.width + 1);
}

/*
** Makes a call in a span that has cells: a type and a table with a column, the
** access and the write grant, a field and a width in the stride, and 1 or more
** rows in the table. A type and a table without cells give way to type 0 and
** table 0.
*/
static void make_span(rule_world_t *w, rule_call_t *c)
{
    const bridge_header_t *h = (const bridge_header_t *)w->own;
    uint32_t slot = rule_next(w) % h->types;
    uint32_t table = rule_next(w) % h->tables;
    uint32_t stride = rule_get(w, RULE_STRIDES, slot);
    uint32_t rows = rule_get(w, RULE_ROWS, table);

    if (!rule_get(w, RULE_COLUMNS, table * h->types + slot) || !rows) {
        slot = 0;
        table = 0;
        stride = rule_get(w, RULE_STRIDES, 0);
        rows = rule_get(w, RULE_ROWS, 0);
    }
    c->s.slot = slot;
    c->s.table = table;
    grant(w, c, stride);
    c->s.first = rule_next(w) % rows;
    c->s.count = 1 + rule_next(w) % (rows - c->s.first);
}

/*
** Makes a call of type 0 in the last table, which has no column of it, with
** the access and the write grant and a field and a width in the stride.
*/
static void make_hole(rule_world_t *w, rule_call_t *c)
{
    const bridge_header_t *h = (const bridge_header_t *)w->own;

    c->s.slot = 0;
    c->s.table = h->tables - 1;
    grant(w, c, rule_get(w, RULE_STRIDES, 0));
    c->s.first = 0;
    c->s.count = 1;
}

/*
** Makes a call, in a system with an access of none, read or write for each
** type or out of a system, and with a write grant or none for each type. One
** call in 8 is in a table without a column of its type. Half of the rest copy
** a span that has cells. The rest pick a slot or the slot
** past the last, a table or the table past the last, and a first row and a
** count near the rows or near 2 to the 32. Half of those grant the slot and
** pick a field in the stride, and the rest pick a field and a width in or
** past the stride.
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
    c.store = rule_next(w) % 2 != 0;
    if (rule_next(w) % 8 == 0) {
        make_hole(w, &c);
        return (c);
    }
    if (rule_next(w) % 2) {
        make_span(w, &c);
        return (c);
    }
    c.s.slot = rule_next(w) % (h->types + 1);
    c.s.table = rule_next(w) % (h->tables + 1);
    stride = c.s.slot < h->types ? rule_get(w, RULE_STRIDES, c.s.slot) : 4;
    rows = c.s.table < h->tables ? rule_get(w, RULE_ROWS, c.s.table) : 0;
    if (c.s.slot < h->types && rule_next(w) % 2)
        grant(w, &c, stride);
    else {
        c.s.field = pick_field(w, stride);
        c.s.width = pick_width(w, stride);
    }
    c.s.first = pick(w, rows);
    c.s.count = pick(w, rows);
    return (c);
}

/*
** The model of the checks, in their order: the slot, the access of the
** system, the write grant, the field, the kind of the type, the table, the
** column and the rows, with first + count in 64 bits. A type that does not
** keep its cells in the columns fails the check of the column. Gives 0 when
** the call passes.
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
    if (!in_columns(w, s->slot))
        return (BRIDGE_NATIVE_CHECK_COLUMN);
    if (s->table >= h->tables)
        return (BRIDGE_NATIVE_CHECK_TABLE);
    if (!rule_get(w, RULE_COLUMNS, s->table * h->types + s->slot))
        return (BRIDGE_NATIVE_CHECK_COLUMN);
    if ((uint64_t)s->first + s->count > rule_get(w, RULE_ROWS, s->table))
        return (BRIDGE_NATIVE_CHECK_ROW);
    return (0);
}
