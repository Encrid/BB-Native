/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The world of the world rule, as Bridge lays it out: 13 types with each kind
** of storage, the table 0 with no row and no column, 1 to 4 tables of 0 to 130
** rows, lists in the row and in the heap, queries and observers.
** The model keeps each place that it gives, so it finds a value with no read of
** the header.
*/
#include <string.h>

#include "world_rule.h"

world_t w;

/* Gives the next number of splitmix64. */
uint64_t next_long(void)
{
    uint64_t z = (w.state += 0x9E37'79B9'7F4A'7C15u);

    z = (z ^ (z >> 30)) * 0xBF58'476D'1CE4'E5B9u;
    z = (z ^ (z >> 27)) * 0x94D0'49BB'1331'11EBu;
    return (z ^ (z >> 31));
}

uint32_t next(uint32_t below)
{
    return ((uint32_t)(next_long() >> 32) % below);
}

bridge_header_t *head(void)
{
    return ((bridge_header_t *)w.own);
}

void put_own(uint32_t list, uint32_t i, uint32_t v)
{
    memcpy(w.own + list + 4 * i, &v, sizeof(v));
}

static void put_shared(uint32_t at, uint32_t v)
{
    memcpy(w.shared + at, &v, sizeof(v));
}

/* Takes len zeroed bytes of the shared memory, aligned on 8. */
static uint32_t take(uint32_t len)
{
    uint32_t at = w.top;

    w.top += (len + 7u) & ~7u;
    memset(w.shared + at, 0, len);
    return (at);
}

/* Fills len bytes with marks of their place. */
static void mark(uint32_t at, uint32_t len)
{
    for (uint32_t i = 0; i < len; i++)
        w.shared[at + i] = (uint8_t)(i * 7 + at);
}

/*
** Draws 0 to 2 lists at the end of a type, and gives its new size. The size of
** a type with a list is a multiple of 8, as the heads of the lists need it.
*/
static uint32_t draw_lists(world_type_t *t, uint32_t size)
{
    world_list_t *l;

    t->list_count = next(WORLD_LISTS + 1);
    for (uint32_t k = 0; k < t->list_count; k++) {
        l = &t->lists[k];
        l->field = (size + 7u) & ~7u;
        l->item = 1u << next(4);
        l->room = next(5);
        size = l->field + 8 + l->room * l->item;
    }
    return (t->list_count ? (size + 7u) & ~7u : size);
}

/* Draws the 13 types, in a turned order. The first 5 are tags. */
static void draw_types(void)
{
    static const uint32_t KINDS[WORLD_TYPES] = { BRIDGE_TABLE, BRIDGE_TOGGLE,
        BRIDGE_SPARSE_SET, BRIDGE_DIRECT_INDEXED, BRIDGE_SINGLETON,
        BRIDGE_TABLE, BRIDGE_TOGGLE, BRIDGE_SPARSE_SET, BRIDGE_DIRECT_INDEXED,
        BRIDGE_SINGLETON, BRIDGE_MESSAGE, BRIDGE_TABLE, BRIDGE_TOGGLE };
    uint32_t turn = next(WORLD_TYPES);
    world_type_t *t;

    for (uint32_t i = 0; i < WORLD_TYPES; i++) {
        t = &w.types[(i + turn) % WORLD_TYPES];
        *t = (world_type_t){ .kind = KINDS[i] };
        if (i < 5)
            continue;
        t->stride = 1 + next(24);
        if (t->kind != BRIDGE_MESSAGE)
            t->stride = draw_lists(t, t->stride);
    }
}

/*
** Draws an entity that no row holds, as Bridge shows it: the index 0 or an
** index that no entity had, with the generation 0, the index of a dead entity,
** with the generation UINT32_MAX, or a live entity with no component of a
** table.
*/
static world_entity_t draw_apart(uint32_t index)
{
    uint32_t pick = next(4);
    uint32_t generation = 1 + next(3);

    if (!index || !pick)
        return ((world_entity_t){ 0 });
    if (pick == 1)
        return ((world_entity_t){ .generation = UINT32_MAX });
    return ((world_entity_t){ .generation = generation, .lives = true });
}

/*
** Draws the entities, and gives each row 1 of them, in a shuffled order. No row
** has the index 0.
*/
static void draw_entities(void)
{
    static const uint32_t ROWS[] = { 0, 1, 2, 63, 64, 65, 128, WORLD_ROWS };
    uint32_t index[WORLD_ENTITIES];
    uint32_t used = 1;
    uint32_t pick;

    w.tables = 2 + next(WORLD_TABLES - 1);
    w.entities = 8;
    w.rows[0] = 0;
    for (uint32_t t = 1; t < w.tables; t++) {
        w.rows[t] = ROWS[next(8)];
        w.entities += w.rows[t];
    }
    for (uint32_t i = 0; i < w.entities; i++) {
        pick = i ? 1 + next(i) : 0;
        index[i] = i;
        index[i] = index[pick];
        index[pick] = i;
        w.e[i] = draw_apart(i);
    }
    for (uint32_t t = 0; t < w.tables; t++)
        for (uint32_t r = 0; r < w.rows[t]; r++) {
            w.held[t][r] = index[used++];
            w.e[w.held[t][r]] = (world_entity_t){ 1 + next(3), t, r, true,
                { 0 } };
        }
}

/* Lays the bits of a toggle, and their count, before its column. */
static void lay_bits(uint32_t t, uint32_t s, uint32_t column)
{
    uint32_t bits = take((WORLD_ROWS + 63) / 64 * 8);
    uint32_t mode = next(4);
    uint32_t count = 0;
    uint32_t some;

    for (uint32_t r = 0; r < w.rows[t]; r++) {
        some = next(40);
        w.on[t][s][r] = mode == 0 || (mode == 1 && !some)
            || (mode == 2 && some < 20);
        count += w.on[t][s][r];
        if (w.on[t][s][r])
            w.shared[bits + r / 8] |= (uint8_t)(1u << r % 8);
    }
    put_shared(column - 16, bits);
    put_shared(column - 12, count);
}

/*
** Lays the column of a type in a table, or none. A tag has no bytes, and the
** table 0 has no column.
*/
static uint32_t lay_column(uint32_t t, uint32_t s)
{
    const world_type_t *type = &w.types[s];
    uint32_t len = w.rows[t] * type->stride;
    uint32_t pick = next(4);
    uint32_t column;

    if (!t || !pick
        || (type->kind != BRIDGE_TABLE && type->kind != BRIDGE_TOGGLE))
        return (0);
    if (type->kind == BRIDGE_TABLE && !type->stride)
        return (BRIDGE_CARRIED);
    if (!w.rows[t] && pick == 1)
        return (BRIDGE_EMPTY_COLUMN);
    column = take(16 + len) + 16;
    mark(column, len);
    if (type->kind == BRIDGE_TOGGLE)
        lay_bits(t, s, column);
    return (column);
}

/* Lays the ids and the columns of a table. */
static void lay_table(uint32_t t)
{
    const bridge_header_t *h = head();
    world_entity_t *e;
    uint64_t id;

    w.blocks[t] = take(w.rows[t] * 8);
    put_shared(h->rows + 4 * t, w.rows[t]);
    put_shared(h->blocks + 4 * t, w.blocks[t]);
    for (uint32_t s = 0; s < WORLD_TYPES; s++) {
        w.column[t][s] = lay_column(t, s);
        put_own(h->column_base, t * WORLD_TYPES + s, w.column[t][s]);
    }
    for (uint32_t r = 0; r < w.rows[t]; r++) {
        e = &w.e[w.held[t][r]];
        id = (uint64_t)e->generation << 32 | w.held[t][r];
        memcpy(w.shared + w.blocks[t] + 8 * r, &id, 8);
        for (uint32_t s = 0; s < WORLD_TYPES; s++)
            if (w.column[t][s])
                e->place[s] = w.column[t][s] + r * w.types[s].stride;
    }
}

/* Lays a sparse set or a direct index: half of the live entities have it. */
static void lay_by_index(uint32_t s)
{
    bool sparse = w.types[s].kind == BRIDGE_SPARSE_SET;
    uint32_t stride = w.types[s].stride;
    uint32_t bits = take((w.entities + 63) / 64 * 8);
    uint32_t base = take(sparse ? w.entities * 4 : 16 + w.entities * stride);
    uint32_t at;

    if (!sparse) {
        put_shared(base, bits);
        base += 16;
    }
    w.kept[s] = base;
    for (uint32_t i = 0; i < w.entities; i++) {
        if (next(2) || !w.e[i].lives)
            continue;
        at = base + i * stride;
        if (sparse)
            at = stride ? take(stride) : BRIDGE_CARRIED;
        mark(at, stride);
        w.e[i].place[s] = at;
        if (sparse)
            put_shared(base + 4 * i, at);
        else
            w.shared[bits + i / 8] |= (uint8_t)(1u << i % 8);
    }
}

/* Lays the value of a singleton, or none in 1 of 3 worlds. */
static void lay_single(uint32_t s)
{
    uint32_t stride = w.types[s].stride;

    if (!next(3))
        return;
    w.kept[s] = stride ? take(stride) : BRIDGE_CARRIED;
    mark(w.kept[s], stride);
}

/*
** Lays the cell of list k of a value: in the row, in the heap, or out of the
** heap, which each reader must refuse. The value can count more items than the
** room.
*/
static void lay_cell(uint32_t s, uint32_t k, uint32_t index, uint32_t value)
{
    const world_type_t *t = &w.types[s];
    const world_list_t *l = &t->lists[k];
    uint32_t cell = t->cells + 8 * (index * t->list_count + k);
    uint32_t pick = next(8);
    uint32_t room = pick < 3 ? l->room : 1 + next(8);
    uint32_t some = next(56);
    uint32_t at = 0;

    if (pick >= 3)
        at = w.heap_lo + 8 * some;
    if (pick == 5)
        at = w.heap_lo - 1 - some;
    if (pick == 6)
        at = w.heap_hi - room * l->item + 1 + some % 8;
    if (pick == 7)
        at = w.heap_hi - room * l->item;
    put_shared(cell, at);
    put_shared(cell + 4, room);
    put_shared(value + l->field + 4, next(room + 3));
}

/* Lays the record of the lists of a type, and a cell for each value. */
static void lay_lists(uint32_t s)
{
    world_type_t *t = &w.types[s];
    uint32_t record;
    uint32_t value;

    if (!t->list_count)
        return;
    record = take(8 + 16 * t->list_count);
    t->cells = take(w.entities * t->list_count * 8);
    put_own(AT_LISTS, s, record);
    put_shared(record, t->list_count);
    put_shared(record + 4, t->cells);
    for (uint32_t k = 0; k < t->list_count; k++) {
        put_shared(record + 8 + 16 * k, t->lists[k].field);
        put_shared(record + 12 + 16 * k, t->lists[k].item);
        put_shared(record + 16 + 16 * k, t->lists[k].room);
    }
    for (uint32_t i = 0; i < w.entities; i++) {
        value = w.e[i].place[s];
        if (t->kind == BRIDGE_SINGLETON)
            value = i ? 0 : w.kept[s];
        for (uint32_t k = 0; value && k < t->list_count; k++)
            lay_cell(s, k, i, value);
    }
}

static void lay_index(void)
{
    bridge_header_t *h = head();
    bridge_entity_t e;

    h->entities = w.entities;
    h->entity_index = take(w.entities * (uint32_t)sizeof(e));
    for (uint32_t i = 0; i < w.entities; i++) {
        e = (bridge_entity_t){ w.e[i].table, w.e[i].row, w.e[i].generation };
        memcpy(w.shared + h->entity_index + i * sizeof(e), &e, sizeof(e));
    }
}

/* Lays 0 to 4 queries and 0 to 4 observers, each with 0 to 4 records. */
static void lay_slots(void)
{
    bridge_header_t *h = head();

    w.queries = next(WORLD_SLOTS + 1);
    w.observers = next(WORLD_SLOTS + 1);
    h->queries = AT_QUERIES;
    h->observers = h->queries + w.queries * (uint32_t)sizeof(bridge_query_t);
    h->column_base = h->observers
        + w.observers * (uint32_t)sizeof(bridge_list_t);
    for (uint32_t q = 0; q < w.queries; q++) {
        w.spans[q] = next(5);
        put_own(h->queries, 2 * q, w.spans[q]);
        put_own(h->queries, 2 * q + 1, AT_SPANS + 64 * q);
    }
    for (uint32_t o = 0; o < w.observers; o++) {
        w.triggers[o] = next(5);
        put_own(h->observers, 2 * o, w.triggers[o]);
        put_own(h->observers, 2 * o + 1, AT_TRIGGERS + 128 * o);
    }
}

/* Lays the values of a type out of the tables, and the lists of each type. */
static void lay_type(uint32_t s)
{
    uint32_t kind = w.types[s].kind;

    w.kept[s] = 0;
    if (kind == BRIDGE_SPARSE_SET || kind == BRIDGE_DIRECT_INDEXED)
        lay_by_index(s);
    if (kind == BRIDGE_SINGLETON)
        lay_single(s);
    lay_lists(s);
    put_own(AT_STRIDE, s, w.types[s].stride);
    put_own(AT_KIND, s, kind);
    put_own(AT_KEPT, s, w.kept[s]);
}

/*
** Makes the world. The 16 bytes before the shared memory lead to bits that are
** all on, so a read of the bits of a type with no cells finds each entity.
*/
void make_world(uint64_t seed)
{
    bridge_header_t *h;
    uint32_t trap;

    w.state = seed;
    w.top = 16;
    w.own = w.memory;
    w.shared = w.memory + WORLD_OWN;
    memset(w.own, 0, WORLD_OWN);
    memset(w.shared, 0xC3, WORLD_SHARED);
    memset(w.shared, 0, 16);
    trap = take((WORLD_ENTITIES + 63) / 64 * 8);
    memset(w.shared + trap, 0xFF, (WORLD_ENTITIES + 63) / 64 * 8);
    put_own(WORLD_OWN - 16, 0, trap);
    w.api.private_base = w.own;
    w.api.shared_base = w.shared;
    draw_types();
    draw_entities();
    h = head();
    *h = (bridge_header_t){ .types = WORLD_TYPES, .tables = w.tables,
        .stride = AT_STRIDE, .write = AT_WRITE, .kind = AT_KIND,
        .kept = AT_KEPT, .lists = AT_LISTS };
    lay_slots();
    h->rows = take(WORLD_TABLES * 4);
    h->blocks = take(WORLD_TABLES * 4);
    for (uint32_t t = 0; t < w.tables; t++)
        lay_table(t);
    lay_index();
    w.heap_lo = take(1'024) + 256;
    w.heap_hi = w.heap_lo + 512;
    h->heap_lo = w.heap_lo;
    h->heap_hi = w.heap_hi;
    mark(w.heap_lo, 512);
    for (uint32_t s = 0; s < WORLD_TYPES; s++)
        lay_type(s);
    memcpy(w.want, w.shared, WORLD_SHARED);
}

/* In a system, each type has an access of none, read or write. */
void draw_grants(void)
{
    uint32_t inside = next(2);

    head()->access = inside ? AT_ACCESS : 0;
    for (uint32_t s = 0; s < WORLD_TYPES; s++) {
        w.own[AT_ACCESS + s] = (uint8_t)next(3);
        put_own(AT_WRITE, s, next(2));
    }
}
