/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The world rule. For each seed of the file {seeds}, a generated world, and
** WORLD_CALLS drawn calls of the readers and the writers of the SDK. Each call
** gives what the model of the world gives, or fails the first check that the
** model fails, in the order slot, access, write, field, then the kind, table,
** column and row, or the id and the value. At the end of a seed, the shared
** memory holds only the turns of the toggles.
**
** A message type has no cells: `has` gives false for each id, and a get fails
** the check of the value. Each next() is in its own statement, so the stream
** of a seed is the same with each compiler.
*/
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rows.h"
#include "seeds.h"
#include "world_rule.h"

constexpr uint32_t WORLD_CALLS = 1'024;
constexpr uint32_t WORLD_TERMS = 70;
constexpr uint32_t WORLD_TEXT = 64;
constexpr uint64_t WORLD_IN_OWN = (uint64_t)1 << 40;
constexpr uint64_t WORLD_NULL = (uint64_t)1 << 41;

/* The functions of a build. */
enum {
    F_RESOLVE, F_HAS, F_ALIVE, F_LIVE, F_LOCATION, F_ENTITY, F_VALUE, F_IS_ON,
    F_SET, F_NEXT, F_COUNT, F_ROOM, F_ITEM, F_TEXT, F_QUERY, F_SPAN, F_LISTED,
    F_ROWS, F_BLOCK, F_TRIGGER, F_MESSAGE, F_REMOVED_HAS, F_REMOVED_VALUE,
    F_SINGLE, F_CELLS, F_INDEX, FUNCTIONS
};

static const char *const F_NAMES[FUNCTIONS] = {
    "resolve", "has", "is_alive", "is_live", "get_location", "get_entity",
    "find_value", "is_on", "set_toggle", "next_on", "list_count", "list_room",
    "list_item", "text_copy", "get_query", "get_span", "get_listed",
    "get_rows", "get_block", "get_trigger", "get_message", "removed_has",
    "removed_value", "get_single", "get_cells", "get_sparse_index"
};

/* The checks that the calls must reach. */
static const uint32_t CHECKS[] = {
    BRIDGE_NATIVE_CHECK_SLOT, BRIDGE_NATIVE_CHECK_ACCESS,
    BRIDGE_NATIVE_CHECK_WRITE, BRIDGE_NATIVE_CHECK_FIELD,
    BRIDGE_NATIVE_CHECK_TABLE, BRIDGE_NATIVE_CHECK_COLUMN,
    BRIDGE_NATIVE_CHECK_ROW, BRIDGE_NATIVE_CHECK_ID, BRIDGE_NATIVE_CHECK_KEPT,
    BRIDGE_NATIVE_CHECK_TOGGLE, BRIDGE_NATIVE_CHECK_QUERY,
    BRIDGE_NATIVE_CHECK_SPAN, BRIDGE_NATIVE_CHECK_LISTED,
    BRIDGE_NATIVE_CHECK_OBSERVER, BRIDGE_NATIVE_CHECK_TRIGGER,
    BRIDGE_NATIVE_CHECK_MESSAGE, BRIDGE_NATIVE_CHECK_REMOVED,
    BRIDGE_NATIVE_CHECK_SIZE, BRIDGE_NATIVE_CHECK_LIST,
    BRIDGE_NATIVE_CHECK_NO_LIST, BRIDGE_NATIVE_CHECK_HEAP
};

static const char *const CHECK_NAMES[] = { BRIDGE_CHECK_TEXTS };

/* The other kinds of input: a has and a get of each kind, and the lists. */
enum {
    REACH_HAS, REACH_HAS_NOT = REACH_HAS + BRIDGE_MESSAGE + 1,
    REACH_GET = REACH_HAS_NOT + BRIDGE_MESSAGE + 1,
    REACH_GET_MESSAGE = REACH_GET + BRIDGE_MESSAGE, REACH_IN_ROW,
    REACH_IN_HEAP, REACH_OVER, REACH_WORDS, REACH_ALL_ON, REACH_NONE_ON,
    REACH_FAR_TERM, REACH_ZERO, REACH_NEVER, REACH_DEAD, REACH_APART,
    REACH_KINDS
};

typedef struct {
    uint32_t fn;
    bridge_native_cell_t c;
    uint32_t list;
    uint64_t id;
    uint32_t table;
    uint32_t row;
    uint32_t i;
    uint32_t size;
    uint32_t room;
    bool on;
    bridge_native_removed_t r;
    bridge_term_t terms[WORLD_TERMS];
    uint32_t check;
    uint64_t want;
    uint32_t text;
} world_call_t;

static world_call_t o;
static seeds_t seeds;
static char room[WORLD_TEXT];
static uint32_t reach_pass[FUNCTIONS];
static uint32_t reach_check[BRIDGE_NATIVE_CHECKS];
static uint32_t reach[REACH_KINDS];

/* The jump back from a check that a call failed, and that check. */
static jmp_buf world_back;
static uint32_t world_check;

static void fail(const bridge_api_t *api, uint32_t check)
{
    (void)api;
    world_check = check;
    longjmp(world_back, 1);
}

static uint32_t read_want(uint32_t at)
{
    uint32_t v;

    memcpy(&v, w.want + at, sizeof(v));
    return (v);
}

/* Gives 0, the last of count, count, 1 more, the most, or one below count. */
static uint32_t near(uint32_t count)
{
    uint32_t pick = next(8);
    uint32_t some = next(count ? count : 1);
    const uint32_t limits[] = { 0, count ? count - 1 : 0, count, count + 1,
        UINT32_MAX };

    return (pick < 5 ? limits[pick] : some);
}

/*
** Draws an id: of a live entity, stale, a number that is no id, past the index,
** of an index that no row holds, or 0.
*/
static uint64_t draw_id(void)
{
    uint32_t pick = next(12);
    uint32_t i = next(w.entities);
    uint32_t t = next(w.tables);
    uint32_t r = next(WORLD_ROWS);
    uint64_t gen;

    if (pick != 4 && w.rows[t])
        i = w.held[t][r % w.rows[t]];
    gen = w.e[i].generation;
    if (pick == 0)
        return (0);
    if (pick == 1)
        return (gen << 32 | (w.entities + r));
    if (pick == 2)
        return ((gen ^ 4u) << 32 | i);
    if (pick == 3)
        return (i);
    return (gen << 32 | i);
}

/*
** The model of an id: the entry of its index with the same generation, or null.
** Bridge gives no id with the generation 0 or UINT32_MAX. An index that no
** entity had shows the first one, and the index of a dead entity the second.
** So the entry of such a number is found, with no value.
*/
static const world_entity_t *find(uint64_t id)
{
    uint32_t i = (uint32_t)id;

    if (i >= w.entities || w.e[i].generation != id >> 32)
        return (nullptr);
    return (&w.e[i]);
}

static bool in_tables(uint32_t kind)
{
    return (kind == BRIDGE_TABLE || kind == BRIDGE_TOGGLE);
}

/* Draws where the cell of the call is: a table and a row, or an id. */
static void draw_place(void)
{
    uint32_t wild = next(4);
    uint32_t slot = o.c.slot < WORLD_TYPES ? o.c.slot : 0;
    uint32_t count;

    o.table = next(w.tables);
    count = w.rows[o.table];
    o.row = next(count ? count : 1);
    if (!wild) {
        o.table = near(w.tables);
        o.row = near(count);
    }
    o.id = draw_id();
    o.c.ab = in_tables(w.types[slot].kind)
        ? BRIDGE_NATIVE_AT(o.table, o.row) : o.id;
}

/* Draws the grants, and grants the slot of the call in 3 of 4 calls. */
static void draw_grant(void)
{
    draw_grants();
    if (!next(4) || o.c.slot >= WORLD_TYPES)
        return;
    w.own[AT_ACCESS + o.c.slot] = BRIDGE_WRITE;
    put_own(AT_WRITE, o.c.slot, 1);
}

/* The model of the grants: the first check that they fail, or 0. */
static uint32_t model_grant(void)
{
    uint32_t need = o.c.store ? BRIDGE_WRITE : BRIDGE_READ;
    uint32_t may;

    if (o.c.slot >= WORLD_TYPES)
        return (BRIDGE_NATIVE_CHECK_SLOT);
    memcpy(&may, w.own + AT_WRITE + 4 * o.c.slot, sizeof(may));
    if (head()->access && w.own[AT_ACCESS + o.c.slot] < need)
        return (BRIDGE_NATIVE_CHECK_ACCESS);
    if (o.c.store && !may)
        return (BRIDGE_NATIVE_CHECK_WRITE);
    if ((uint64_t)o.c.field + o.c.width > w.types[o.c.slot].stride)
        return (BRIDGE_NATIVE_CHECK_FIELD);
    return (0);
}

/* The model of a place in the tables: the first check that it fails, or 0. */
static uint32_t model_row(bool rows)
{
    if (o.table >= w.tables)
        return (BRIDGE_NATIVE_CHECK_TABLE);
    if (!w.column[o.table][o.c.slot])
        return (BRIDGE_NATIVE_CHECK_COLUMN);
    if (rows && o.row >= w.rows[o.table])
        return (BRIDGE_NATIVE_CHECK_ROW);
    return (0);
}

/* The model of a cell: its check or 0, and its place in the shared memory. */
static uint32_t model_cell(void)
{
    uint32_t check = model_grant();
    const world_entity_t *e = find(o.id);
    uint32_t kind = check ? 0 : w.types[o.c.slot].kind;
    uint32_t at;

    if (check)
        return (check);
    if (in_tables(kind)) {
        check = model_row(true);
        if (check)
            return (check);
        e = &w.e[w.held[o.table][o.row]];
    }
    if (kind != BRIDGE_SINGLETON && (!e || (!in_tables(kind) && !o.id)))
        return (BRIDGE_NATIVE_CHECK_ID);
    at = kind == BRIDGE_SINGLETON ? w.kept[o.c.slot] : e->place[o.c.slot];
    reach[REACH_GET + kind] += kind == BRIDGE_MESSAGE || at;
    o.want = at + o.c.field;
    return (at ? 0 : BRIDGE_NATIVE_CHECK_KEPT);
}

static void draw_resolve(void)
{
    uint32_t wild = next(8);
    uint32_t stride;

    o.c.slot = next(WORLD_TYPES);
    stride = w.types[o.c.slot].stride;
    o.c.field = next(stride + 1);
    o.c.width = next(stride - o.c.field + 1);
    o.c.store = next(2) != 0;
    if (wild == 0)
        o.c.slot = WORLD_TYPES + next(2);
    if (wild == 1)
        o.c.width = stride - o.c.field + 1;
    if (wild == 2)
        o.c.field = UINT32_MAX - next(4);
    draw_place();
    draw_grant();
    o.check = model_cell();
}

static void draw_has(void)
{
    const world_entity_t *e;
    uint32_t kind;
    bool has;

    o.c.slot = next(WORLD_TYPES + 1);
    o.id = draw_id();
    e = find(o.id);
    if (o.c.slot == WORLD_TYPES)
        return;
    kind = w.types[o.c.slot].kind;
    has = e && e->place[o.c.slot];
    if (kind == BRIDGE_SINGLETON)
        has = w.kept[o.c.slot] != 0;
    if (e)
        reach[(has ? REACH_HAS : REACH_HAS_NOT) + kind]++;
    o.want = has;
}

static void draw_entity(void)
{
    const world_entity_t *e;

    o.id = draw_id();
    o.c.slot = next(WORLD_TYPES);
    e = find(o.id);
    if (o.fn == F_ALIVE || o.fn == F_LIVE)
        o.want = e && (o.id || o.fn == F_ALIVE);
    if (o.fn != F_ENTITY) {
        reach[REACH_ZERO] += !o.id;
        reach[REACH_NEVER] += e && o.id && !e->generation;
        reach[REACH_DEAD] += e && e->generation == UINT32_MAX;
        reach[REACH_APART] += e && e->lives && !e->table;
    }
    if (o.fn == F_LOCATION)
        o.want = e ? BRIDGE_NATIVE_AT(e->table, e->row) : UINT64_MAX;
    if (o.fn == F_VALUE && e && in_tables(w.types[o.c.slot].kind))
        o.want = e->place[o.c.slot];
    if (o.fn != F_ENTITY)
        return;
    o.table = near(w.tables);
    o.row = near(o.table < w.tables ? w.rows[o.table] : 1);
    if (o.table >= w.tables)
        o.check = BRIDGE_NATIVE_CHECK_TABLE;
    else if (o.row >= w.rows[o.table])
        o.check = BRIDGE_NATIVE_CHECK_ROW;
    else
        o.want = (uint64_t)w.e[w.held[o.table][o.row]].generation << 32
            | w.held[o.table][o.row];
}

/* Turns a row of the model, and the bit and the count that it states. */
static void model_turn(void)
{
    bool *on = &w.on[o.table][o.c.slot][o.row];
    uint32_t column = w.column[o.table][o.c.slot];
    uint32_t at = read_want(column - 16) + o.row / 8;
    uint32_t count = read_want(column - 12);

    if (*on == o.on)
        return;
    *on = o.on;
    w.want[at] ^= (uint8_t)(1u << o.row % 8);
    count = o.on ? count + 1 : count - 1;
    memcpy(w.want + column - 12, &count, sizeof(count));
}

/* The model of next_on: the next row on, or the count of the rows. */
static uint32_t model_next(void)
{
    const bool *on = w.on[o.table][o.c.slot];
    uint32_t rows = w.rows[o.table];
    uint32_t sum = 0;
    uint32_t row = o.row;

    for (uint32_t r = 0; r < rows; r++)
        sum += on[r];
    reach[REACH_ALL_ON] += rows && sum == rows;
    reach[REACH_NONE_ON] += rows && !sum;
    while (row < rows && !on[row])
        row++;
    reach[REACH_WORDS] += row < rows && row / 64 > o.row / 64;
    return (row < rows ? row : rows);
}

static void draw_toggle(void)
{
    uint32_t wild = next(8);

    o.c.slot = next(WORLD_TYPES);
    while (wild && w.types[o.c.slot].kind != BRIDGE_TOGGLE)
        o.c.slot = (o.c.slot + 1) % WORLD_TYPES;
    if (wild == 1)
        o.c.slot = WORLD_TYPES;
    o.c.field = 0;
    o.c.width = 0;
    o.c.store = o.fn == F_SET;
    o.on = next(2) != 0;
    draw_place();
    o.c.ab = BRIDGE_NATIVE_AT(o.table, o.row);
    draw_grant();
    o.check = model_grant();
    if (!o.check && w.types[o.c.slot].kind != BRIDGE_TOGGLE)
        o.check = BRIDGE_NATIVE_CHECK_TOGGLE;
    if (!o.check)
        o.check = model_row(o.fn != F_NEXT);
    if (o.check)
        return;
    if (o.fn == F_NEXT)
        o.want = model_next();
    if (o.fn == F_IS_ON)
        o.want = w.on[o.table][o.c.slot][o.row];
    if (o.fn == F_SET)
        model_turn();
}

/* Draws the head of a list, in 7 of 8 calls when the slot has one. */
static void draw_head(void)
{
    uint32_t wild = next(8);
    const world_type_t *t;

    o.c.slot = next(WORLD_TYPES);
    for (uint32_t k = 0; k < WORLD_TYPES && !w.types[o.c.slot].list_count;
        k++)
        o.c.slot = (o.c.slot + (wild != 0)) % WORLD_TYPES;
    t = &w.types[o.c.slot];
    o.list = t->list_count;
    o.c.field = 0;
    o.c.width = 0;
    if (wild > 1 && t->list_count) {
        o.list = next(t->list_count);
        o.c.field = t->lists[o.list].field;
        o.c.width = 8;
    }
    o.c.store = next(2) != 0;
    draw_place();
    draw_grant();
}

/* The model of the calls of a list, from the cell that the world lays. */
static void draw_list(void)
{
    const world_type_t *t;
    uint32_t index;
    uint32_t have;
    uint32_t count;
    uint32_t items;
    uint32_t cell;

    draw_head();
    o.i = next(12);
    o.room = next(12);
    o.check = model_cell();
    if (o.check)
        return;
    t = &w.types[o.c.slot];
    if (o.list == t->list_count) {
        o.check = BRIDGE_NATIVE_CHECK_NO_LIST;
        return;
    }
    index = (uint32_t)o.id;
    if (in_tables(t->kind))
        index = w.held[o.table][o.row];
    if (t->kind == BRIDGE_SINGLETON)
        index = 0;
    cell = t->cells + 8 * (index * t->list_count + o.list);
    items = read_want(cell);
    have = read_want(cell + 4);
    count = read_want((uint32_t)o.want + 4);
    if (items && (items < w.heap_lo
        || items + have * t->lists[o.list].item > w.heap_hi)) {
        o.check = BRIDGE_NATIVE_CHECK_HEAP;
        return;
    }
    reach[items ? REACH_IN_HEAP : REACH_IN_ROW]++;
    reach[REACH_OVER] += count > have;
    items = items ? items : (uint32_t)o.want + 8;
    count = count < have ? count : have;
    o.want = o.fn == F_ROOM ? have : count;
    if (o.fn == F_ITEM && o.i >= have)
        o.check = BRIDGE_NATIVE_CHECK_LIST;
    if (o.fn == F_ITEM)
        o.want = items + o.i * t->lists[o.list].item;
    if (o.fn == F_TEXT)
        o.text = count <= o.room ? count : 0;
    o.i = o.fn == F_TEXT ? items : o.i;
}

/* Draws a call of a query, or of the span of a table. */
static void draw_query(void)
{
    uint32_t at;

    o.table = next(w.tables);
    o.row = near(w.queries);
    if (o.fn == F_QUERY) {
        o.check = o.row < w.queries ? 0 : BRIDGE_NATIVE_CHECK_QUERY;
        o.want = WORLD_IN_OWN | (AT_QUERIES + 8ull * o.row);
        return;
    }
    if (o.fn == F_ROWS)
        o.want = w.rows[o.table];
    if (o.fn == F_BLOCK)
        o.want = w.blocks[o.table];
    if (o.fn == F_ROWS || o.fn == F_BLOCK)
        return;
    o.row = next(w.queries ? w.queries : 1);
    o.i = near(w.queries ? w.spans[o.row] : 0);
    at = AT_SPANS + 64 * o.row;
    for (uint32_t k = 0; k < 16; k++)
        put_own(at, k, next(UINT32_MAX));
    if (!w.queries || o.i >= w.spans[o.row])
        o.check = o.fn == F_SPAN ? BRIDGE_NATIVE_CHECK_SPAN
            : BRIDGE_NATIVE_CHECK_LISTED;
    else if (o.fn == F_SPAN)
        o.want = WORLD_IN_OWN | (at + 4ull * o.i);
    else
        memcpy(&o.want, w.own + at + 8 * o.i, 8);
}

/* The model of the place of value k of a removed entity: its check or 0. */
static uint32_t model_removed(void)
{
    uint32_t at = AT_REMOVED + (o.r.count + 63) / 64 * 8;
    uint32_t bytes = 0;
    bool none;

    for (uint32_t j = 0; j <= o.i; j++) {
        if (o.terms[j].slot >= WORLD_TYPES)
            return (BRIDGE_NATIVE_CHECK_SLOT);
        none = o.terms[j].oper == BRIDGE_NOT
            || o.terms[j].oper == BRIDGE_TARGET_NOT;
        at = (at + bytes + 7) / 8 * 8;
        bytes = none ? 0 : w.types[o.terms[j].slot].stride;
    }
    o.want = WORLD_IN_OWN | at;
    if (o.size == UINT32_MAX)
        o.size = bytes;
    return (o.size == bytes ? 0 : BRIDGE_NATIVE_CHECK_SIZE);
}

/* Draws the removed values of the trigger of the call: their terms and bits. */
static void draw_removed(uint32_t trigger)
{
    uint32_t many = next(4);
    uint32_t bad = next(8);
    uint32_t none = next(8);
    uint32_t some = next(24);

    o.r.count = many ? 1 + next(6) : 1 + next(WORLD_TERMS);
    o.r.terms = o.terms;
    for (uint32_t k = 0; k < o.r.count; k++) {
        o.terms[k] = (bridge_term_t){ .slot = next(WORLD_TYPES) };
        o.terms[k].oper = (uint8_t)(1 + next(7));
    }
    if (!bad)
        o.terms[next(o.r.count)].slot = WORLD_TYPES;
    for (uint32_t k = 0; k < 4; k++)
        put_own(AT_REMOVED, k, (uint32_t)next_long());
    put_own(trigger, 3, none ? AT_REMOVED : 0);
    o.i = near(o.r.count);
    o.size = many ? UINT32_MAX : some;
    if (!none || o.i >= o.r.count) {
        o.check = BRIDGE_NATIVE_CHECK_REMOVED;
        return;
    }
    reach[REACH_FAR_TERM] += o.i >= 64;
    if (o.fn == F_REMOVED_VALUE)
        o.check = model_removed();
    else
        o.want = w.own[AT_REMOVED + o.i / 8] >> o.i % 8 & 1u;
}

/* Draws a call of an observer: a trigger, a message or a removed value. */
static void draw_observer(void)
{
    uint32_t at;

    o.r.observer = next(4) ? next(w.observers ? w.observers : 1)
        : near(w.observers);
    if (o.r.observer >= w.observers) {
        o.check = BRIDGE_NATIVE_CHECK_OBSERVER;
        return;
    }
    o.r.i = near(w.triggers[o.r.observer]);
    o.size = 1 + next(24);
    at = AT_TRIGGERS + 128 * o.r.observer;
    if (o.r.i >= w.triggers[o.r.observer]) {
        o.check = o.fn == F_MESSAGE ? BRIDGE_NATIVE_CHECK_MESSAGE
            : BRIDGE_NATIVE_CHECK_TRIGGER;
        return;
    }
    o.want = WORLD_IN_OWN
        | (at + o.r.i * (o.fn == F_MESSAGE ? o.size : 16ull));
    if (o.fn == F_REMOVED_HAS || o.fn == F_REMOVED_VALUE)
        draw_removed(at + 16 * o.r.i);
}

static void draw_call(void)
{
    uint32_t slot = next(WORLD_TYPES);

    o = (world_call_t){ .fn = next(FUNCTIONS) };
    if (o.fn == F_RESOLVE)
        draw_resolve();
    else if (o.fn == F_HAS)
        draw_has();
    else if (o.fn <= F_VALUE)
        draw_entity();
    else if (o.fn <= F_NEXT)
        draw_toggle();
    else if (o.fn <= F_TEXT)
        draw_list();
    else if (o.fn <= F_BLOCK)
        draw_query();
    else if (o.fn <= F_REMOVED_VALUE)
        draw_observer();
    else {
        o.c.slot = slot;
        o.want = w.kept[slot];
        if (o.fn == F_SINGLE && !w.kept[slot])
            o.want = WORLD_NULL;
    }
}

/* Gives the place of an address: in the shared memory, or in the private. */
static uint64_t place_of(const void *at)
{
    const uint8_t *p = at;

    if (!p)
        return (WORLD_NULL);
    if (p >= w.shared)
        return ((uint64_t)(p - w.shared));
    return (WORLD_IN_OWN | (uint64_t)(p - w.own));
}

/* Runs a call of a cell, a list or a toggle. */
static uint64_t run_cell(const world_build_t *b)
{
    switch (o.fn) {
    case F_RESOLVE: return (place_of(b->resolve(&w.api, &o.c)));
    case F_HAS: return (b->has(&w.api, o.c.slot, o.id));
    case F_IS_ON:
        return (b->is_on(&w.api, o.c.slot, o.table, o.row));
    case F_SET: b->set_toggle(&w.api, &o.c, o.on); return (0);
    case F_NEXT:
        return (b->next_on(&w.api, o.c.slot, o.table, o.row));
    case F_COUNT: return (b->list_count(&w.api, &o.c));
    case F_ROOM: return (b->list_room(&w.api, &o.c));
    case F_ITEM: return (place_of(b->list_item(&w.api, &o.c, o.i)));
    default: return (b->text_copy(&w.api, &o.c, room, o.room));
    }
}

/* Runs a call of an entity, a query, an observer or a kept cell. */
static uint64_t run_other(const world_build_t *b)
{
    bridge_query_t q = { w.queries ? w.spans[o.row % WORLD_SLOTS] : 0,
        AT_SPANS + 64 * (o.row % WORLD_SLOTS) };

    switch (o.fn) {
    case F_ALIVE: return (b->is_alive(&w.api, o.id));
    case F_LIVE: return (b->is_live(&w.api, o.id));
    case F_LOCATION: return (b->get_location(&w.api, o.id));
    case F_ENTITY: return (b->get_entity(&w.api, o.table, o.row));
    case F_VALUE: return (b->find_value(&w.api, o.id, o.c.slot));
    case F_QUERY: return (place_of(b->get_query(&w.api, o.row)));
    case F_SPAN: return (place_of(b->get_span(&w.api, &q, o.i)));
    case F_LISTED: return (b->get_listed(&w.api, &q, o.i));
    case F_ROWS: return (b->get_rows(&w.api, &o.table));
    case F_BLOCK: return (place_of(b->get_block(&w.api, &o.table)));
    case F_TRIGGER:
        return (place_of(b->get_trigger(&w.api, o.r.observer, o.r.i)));
    case F_MESSAGE:
        return (place_of(b->get_message(&w.api, o.r.observer, o.r.i,
            o.size)));
    case F_REMOVED_HAS: return (b->removed_has(&w.api, &o.r, o.i));
    case F_REMOVED_VALUE:
        return (place_of(b->removed_value(&w.api, &o.r, o.i, o.size)));
    case F_SINGLE: return (place_of(b->get_single(&w.api, o.c.slot)));
    case F_CELLS: return (b->get_cells(&w.api, o.c.slot));
    default:
        return (place_of(b->get_sparse_index(&w.api, o.c.slot)));
    }
}

/* Runs the call, and gives the check that it failed, or 0. */
static uint32_t run_call(const world_build_t *b, uint64_t *got)
{
    if (setjmp(world_back))
        return (world_check);
    *got = o.fn <= F_HAS || (o.fn >= F_IS_ON && o.fn <= F_TEXT) ? run_cell(b)
        : run_other(b);
    return (0);
}

/* Checks the room of a copied text: its bytes, and no other one. */
static bool right_text(void)
{
    for (uint32_t i = o.text; i < WORLD_TEXT; i++)
        if (room[i] != 0x5A)
            return (false);
    return (!o.text || !memcmp(room, w.want + o.i, o.text));
}

/* Prints the fault of a drawn call, and gives false, or gives true. */
static bool call_holds(const world_build_t *b, uint64_t seed, uint32_t i)
{
    uint64_t got = 0;
    uint32_t check;

    draw_call();
    memset(room, 0x5A, sizeof(room));
    check = run_call(b, &got);
    reach_pass[o.fn] += !o.check;
    reach_check[o.check]++;
    if (check == o.check && (check || (got == o.want && right_text())))
        return (true);
    printf("seed %llu: call %u: %s of slot %u, kind %u, id %llx, table %u, "
        "row %u, index %u: the model gives check %u and %llx, the header "
        "check %u and %llx\n", (unsigned long long)seed, i, F_NAMES[o.fn],
        o.c.slot, o.c.slot < WORLD_TYPES ? w.types[o.c.slot].kind : 0,
        (unsigned long long)o.id, o.table, o.row, o.i, o.check,
        (unsigned long long)o.want, check, (unsigned long long)got);
    return (false);
}

static bool seed_holds(const world_build_t *b, uint64_t seed)
{
    w.api = (bridge_api_t){ .fail = fail };
    make_world(seed);
    for (uint32_t i = 0; i < WORLD_CALLS; i++)
        if (!call_holds(b, seed, i))
            return (false);
    if (!memcmp(w.want, w.shared, WORLD_SHARED))
        return (true);
    printf("seed %llu: the shared memory is not the one of the model\n",
        (unsigned long long)seed);
    return (false);
}

/* Prints each kind of input that no seed reached, and gives the count. */
static uint32_t missed(void)
{
    uint32_t count = 0;

    for (uint32_t k = 0; k < FUNCTIONS; k++)
        if (!reach_pass[k]) {
            printf("the world rule reached no good call of %s\n", F_NAMES[k]);
            count++;
        }
    for (uint32_t k = 0; k < sizeof(CHECKS) / sizeof(*CHECKS); k++)
        if (!reach_check[CHECKS[k]]) {
            printf("the world rule reached no call of the check: %s\n",
                CHECK_NAMES[CHECKS[k]]);
            count++;
        }
    for (uint32_t k = 0; k < REACH_KINDS; k++)
        if (!reach[k] && k != REACH_HAS && k != REACH_HAS_NOT
            && k != REACH_GET && k != REACH_HAS + BRIDGE_MESSAGE) {
            printf("the world rule reached no input of kind %u\n", k);
            count++;
        }
    if (!count)
        printf("the world rule reached each kind of input\n");
    return (count);
}

/* Gives the build of a row: whole, or the name of a cut. */
static const world_build_t *find_build(const char *name)
{
    static const struct {
        const char *name;
        const world_build_t *build;
    } BUILDS[] = { { "whole", &WORLD_WHOLE }, { "has", &WORLD_HAS },
        { "kept", &WORLD_KEPT }, { "row", &WORLD_ROW }, { "id", &WORLD_ID },
        { "zero", &WORLD_ZERO }, { "live", &WORLD_LIVE },
        { "trigger", &WORLD_TRIGGER }, { "span", &WORLD_SPAN },
        { "turn", &WORLD_TURN }, { "next", &WORLD_NEXT },
        { "count", &WORLD_COUNT }, { "heap", &WORLD_HEAP },
        { "removed", &WORLD_REMOVED }, { "place", &WORLD_PLACE } };

    for (uint32_t k = 0; k < sizeof(BUILDS) / sizeof(*BUILDS); k++)
        if (!strcmp(name, BUILDS[k].name))
            return (BUILDS[k].build);
    return (nullptr);
}

/* Runs each seed for the whole build. A cut stops at its first failed seed. */
static int run(int argc, char **argv)
{
    const world_build_t *b = argc > 1 ? find_build(argv[1]) : nullptr;
    bool whole = b == &WORLD_WHOLE;
    uint32_t held = 0;
    bool good;

    if (!b)
        return (printf("FAIL: give whole or a cut\n"), 1);
    memset(reach, 0, sizeof(reach));
    memset(reach_pass, 0, sizeof(reach_pass));
    memset(reach_check, 0, sizeof(reach_check));
    for (uint32_t k = 0; k < seeds.count && (whole || held == k); k++)
        held += seed_holds(b, seeds.at[k]);
    good = !(whole && missed()) && held == seeds.count;
    printf("the world rule %s: %u seeds hold of %u\n",
        good ? "held" : "failed", held, seeds.count);
    return (good ? 0 : 1);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc < 2 || !seeds_read(&seeds, argv[1]))
        return (printf("FAIL: give the file of the seeds, then a build\n"), 1);
    return (argc > 2 ? run(argc - 1, argv + 1) : rows_run(run));
}
