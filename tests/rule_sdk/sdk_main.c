/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The rules of the lookup and arena functions of the SDK. For each seed of
** 1 to SDK_SEEDS, a generated header world and SDK_CALLS generated calls.
** Each call must give what the model of its contract gives, and must write
** no byte that the model does not write. A seed that breaks the rule prints
** its seed, its call and the fault. The last line gives the count of the
** seeds that hold.
**
** The arena rule: lend, put, BRIDGE_NATIVE_STATE, take and ask give the
** free place (the used bytes rounded up to 8) when the length fits in the
** rest of the scratch arena, or 0, and an ask of a room near 2 to the 32
** gives 0. The bounds rule: in_arena gives true only when at is in the arena
** and at + len is not past its end. The value rule: is_alive and find_value
** give the alive state and the value of an id, and 0 for an index past the
** entities, a stale generation, or a table without the column. The room
** rule: has_room gives true only when the room left is the bytes or more.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rows.h"
#include "sdk_rule.h"

constexpr uint32_t SDK_SEEDS = 64;
constexpr uint32_t SDK_CALLS = 128;
constexpr uint32_t SDK_OWN = 8'192;
constexpr uint32_t SDK_SHARED = 4'096;
constexpr uint32_t SDK_DATA = 1'024;
constexpr uint32_t SDK_COLUMNS = 1'024;
constexpr uint32_t SDK_STRIDES = 1'536;
constexpr uint32_t SDK_ENTITIES = 64;
constexpr uint32_t SDK_PAST = 4;
static_assert(sizeof(bridge_header_t) <= SDK_DATA);

typedef struct {
    bridge_api_t api;
    alignas(8) uint8_t own[SDK_OWN];
    alignas(8) uint8_t shared[SDK_SHARED];
    alignas(8) uint8_t before[SDK_OWN];
    alignas(8) uint8_t want[SDK_OWN];
    uint8_t bytes[2'048];
    uint64_t state;
    uint32_t asked;
    uint32_t asks;
} sdk_world_t;

static sdk_world_t w;

/* Gives the next number of splitmix64, cut to 32 bits. */
static uint32_t next(void)
{
    uint64_t z = (w.state += 0x9E37'79B9'7F4A'7C15u);

    z = (z ^ (z >> 30)) * 0xBF58'476D'1CE4'E5B9u;
    z = (z ^ (z >> 27)) * 0x94D0'49BB'1331'11EBu;
    return ((uint32_t)((z ^ (z >> 31)) >> 32));
}

static bridge_header_t *head(void)
{
    return ((bridge_header_t *)w.own);
}

/* The fake describe: it keeps the place it got, and gives a mark of it. */
static uint32_t describe(const bridge_api_t *api, uint32_t at)
{
    (void)api;
    w.asked = at;
    w.asks++;
    return (at ^ 0x5A5Au);
}

static void fail(const bridge_api_t *api, uint32_t check)
{
    (void)api;
    printf("FAIL: the fake api got the check %u\n", check);
    exit(2);
}

/* Makes the world of a seed: random bytes, then the header of the seed. */
static void make_world(uint64_t seed)
{
    bridge_header_t *h = head();

    w.state = seed;
    w.api = (bridge_api_t){};
    w.api.describe = describe;
    w.api.fail = fail;
    w.api.private_base = w.own;
    w.api.shared_base = w.shared;
    for (uint32_t k = 0; k < SDK_OWN; k++)
        w.own[k] = (uint8_t)next();
    for (uint32_t k = 0; k < SDK_SHARED; k++)
        w.shared[k] = (uint8_t)next();
    for (uint32_t k = 0; k < sizeof(w.bytes); k++)
        w.bytes[k] = (uint8_t)next();
    memset(w.own, 0, SDK_DATA);
    h->scratch = 2'048 + 8 * (next() % 16);
    h->scratch_len = next() % 1'025;
}

/* Gives the used bytes of a call: in the arena, at its end, or past it. */
static uint32_t pick_used(uint32_t len)
{
    const uint32_t used[7] = { 0, next() % (len + 1), len, len ? len - 1 : 0,
        len + 1, len + 8, next() % (len + 64) };

    return (used[next() % 7]);
}

/* Gives the free room of the model, or 0 when the used bytes are past it. */
static uint32_t room_of(const bridge_header_t *h)
{
    uint32_t free = (h->scratch_used + 7u) & ~7u;

    return (free <= h->scratch_len ? h->scratch_len - free : 0);
}

/* Gives a length near the free room, or a small one. */
static uint32_t pick_len(uint32_t room)
{
    const uint32_t lens[10] = { 0, 1, 8, room ? room - 1 : 0, room,
        room + 1, room + 7, room + 8, room + 9, next() % 64 };

    return (lens[next() % 10]);
}

/* Gives a length near 2 to the 32 or near the free room. */
static uint32_t pick_wide(uint32_t room)
{
    const uint32_t lens[5] = { UINT32_MAX, UINT32_MAX - 3, UINT32_MAX - 63,
        UINT32_MAX - 64, room >= 24 ? room - 24 : 0 };

    return (next() % 2 ? lens[next() % 5] : pick_len(room));
}

/*
** The model of the arena: gives the place of len bytes and writes the want
** of the memory, or gives 0. With take, the used bytes move to the end.
*/
static uint32_t model_take(uint32_t len, bool move)
{
    bridge_header_t *h = (bridge_header_t *)w.want;
    uint32_t free = (h->scratch_used + 7u) & ~7u;

    if ((uint64_t)free + len > h->scratch_len
        || h->scratch_used > UINT32_MAX - 7u)
        return (0);
    if (move)
        h->scratch_used = free + len;
    return (h->scratch + free);
}

/* Gives a text of the fault of an arena call, or nullptr. */
static const char *arena_call(const sdk_build_t *b, uint32_t *len_out)
{
    bridge_header_t *h = head();
    uint32_t op = next() % 5;
    uint32_t len = op >= 3 ? pick_wide(room_of(h)) : pick_len(room_of(h));
    uint32_t got;
    uint32_t want;
    bridge_lookup_t l = { sizeof(l), next(), next(), next(), 0, 0 };
    bridge_lookup_t s = { sizeof(l), next(), 0, next(), 0, 0 };
    uint32_t lead = (len + 7u) & ~7u;

    *len_out = len;
    h->scratch_used = pick_used(h->scratch_len);
    memcpy(w.before, w.own, SDK_OWN);
    memcpy(w.want, w.own, SDK_OWN);
    w.asks = 0;
    if (op == 0 || op == 1) {
        want = model_take(len, op == 1);
        if (want)
            memcpy(w.want + want, w.bytes, len);
        got = op ? b->put(&w.api, w.bytes, len)
            : b->lend(&w.api, w.bytes, len);
    } else if (op == 2) {
        want = model_take(sizeof(s), true);
        if (want)
            memcpy(w.want + want, &s, sizeof(s));
        got = b->state(&w.api, s.name, s.index);
    } else if (op == 3) {
        want = model_take(len, true);
        got = b->take(&w.api, len);
    } else {
        want = len > UINT32_MAX - 64u ? 0
            : model_take(lead + (uint32_t)sizeof(l), true);
        l.out = want;
        l.out_len = len;
        if (want)
            memcpy(w.want + want + lead, &l, sizeof(l));
        l.out = 0;
        l.out_len = 0;
        got = b->ask(&w.api, &l, len);
        if (want && (w.asks != 1 || w.asked != want + lead))
            return ("the ask did not call describe at the lookup");
        if (want && got != ((want + lead) ^ 0x5A5Au))
            return ("the ask did not give what describe gave");
        if (!want && w.asks)
            return ("an ask that gives 0 called describe");
        got = want && got ? want : got;
    }
    if (got != want)
        return ("the place is not the place of the model");
    if (memcmp(w.want, w.own, SDK_OWN))
        return ("the memory is not the memory of the model");
    return (nullptr);
}

/* Gives a text of the fault of an in_arena call, or nullptr. */
static const char *bounds_call(const sdk_build_t *b, uint32_t *len_out)
{
    bridge_header_t *h = head();
    uint32_t lo = next() % 512;
    uint32_t hi = lo + next() % 512;
    const uint32_t ats[6] = { lo ? lo - 1 : 0, lo, hi, hi + 1, next(),
        lo + (hi - lo) / 2 };
    uint32_t at = ats[next() % 6];
    uint32_t span = at <= hi ? hi - at : 0;
    const uint32_t lens[6] = { 0, span, span + 1, UINT32_MAX, next() % 600,
        UINT32_MAX - at + 1 };
    uint32_t len = lens[next() % 6];
    bool want = at >= lo && at <= hi && (uint64_t)at + len <= hi;

    *len_out = len;
    h->arena_lo = lo;
    h->arena_hi = hi;
    if (b->in_arena(&w.api, at, len) != want)
        return (want ? "in_arena gives false for a span in the arena"
            : "in_arena gives true for a span out of the arena");
    return (nullptr);
}

/*
** Makes the entities of a value world: 1 to 16 entities, and SDK_PAST more
** entries past them, each in a table and a row with a column, so a read past
** the entities stays in the memory. Generations are 0 to 3.
*/
static void make_values(uint32_t *types, uint32_t *tables)
{
    bridge_header_t *h = head();
    bridge_entity_t *e = (bridge_entity_t *)(w.shared + SDK_ENTITIES);
    uint32_t *base = (uint32_t *)(w.own + SDK_COLUMNS);
    uint32_t *stride = (uint32_t *)(w.own + SDK_STRIDES);

    *types = 1 + next() % 4;
    *tables = 1 + next() % 3;
    h->types = *types;
    h->tables = *tables;
    h->entity_index = SDK_ENTITIES;
    h->entities = 1 + next() % 16;
    h->column_base = SDK_COLUMNS;
    h->stride = SDK_STRIDES;
    for (uint32_t s = 0; s < *types; s++)
        stride[s] = 4 * (1 + next() % 4);
    for (uint32_t k = 0; k < *types * *tables; k++)
        base[k] = next() % 3 ? 512 + 64 * k : 0;
    for (uint32_t i = 0; i < h->entities + SDK_PAST; i++)
        e[i] = (bridge_entity_t){ next() % *tables, next() % 8, next() % 4 };
}

/* Gives a text of the fault of an is_alive or find_value call, or nullptr. */
static const char *value_call(const sdk_build_t *b, uint32_t *len_out)
{
    const bridge_header_t *h = head();
    const bridge_entity_t *e = (const bridge_entity_t *)(w.shared
        + SDK_ENTITIES);
    const uint32_t *base = (const uint32_t *)(w.own + SDK_COLUMNS);
    const uint32_t *stride = (const uint32_t *)(w.own + SDK_STRIDES);
    uint32_t index = next() % (h->entities + SDK_PAST);
    uint32_t gens[4] = { e[index].generation, e[index].generation ^ 1u,
        e[index].generation + 2, next() };
    uint32_t gen = gens[next() % 4];
    uint64_t id = (uint64_t)gen << 32 | index;
    uint32_t slot = next() % h->types;
    bool alive = index < h->entities && e[index].generation == gen;
    uint32_t at = alive ? base[e[index].table * h->types + slot] : 0;
    uint32_t want = at ? at + e[index].row * stride[slot] : 0;

    *len_out = (uint32_t)(id >> 32);
    if (b->is_alive(&w.api, id) != alive)
        return (alive ? "is_alive gives false for a live id"
            : "is_alive gives true for an id that is not live");
    if (b->find_value(&w.api, id, slot) != want)
        return ("find_value does not give the value of the model");
    return (nullptr);
}

/* Gives a text of the fault of a has_room call, or nullptr. */
static const char *room_call(const sdk_build_t *b, uint32_t *len_out)
{
    bridge_header_t *h = head();
    uint32_t left = next() % 2 ? next() % 256 : next();
    const uint32_t bytes[6] = { 0, left, left + 1, left ? left - 1 : 0,
        UINT32_MAX, next() % 256 };
    uint32_t len = bytes[next() % 6];

    *len_out = len;
    h->changes_left = left;
    if (b->has_room(&w.api, len) != (left >= len))
        return (left >= len ? "has_room gives false with the room"
            : "has_room gives true without the room");
    return (nullptr);
}

typedef const char *(*sdk_call_t)(const sdk_build_t *b, uint32_t *len);

typedef struct {
    const char *name;
    sdk_call_t call;
    const char *cuts[4];
    const sdk_build_t *builds[4];
} sdk_rule_t;

static const sdk_rule_t RULES[4] = {
    { "arena", arena_call, { "lend", "take", "ask" },
        { &SDK_LEND, &SDK_TAKE, &SDK_ASK } },
    { "bounds", bounds_call, { "length" }, { &SDK_BOUNDS } },
    { "value", value_call, { "index", "stale", "lack" },
        { &SDK_ALIVE, &SDK_STALE, &SDK_LACK } },
    { "room", room_call, { "more" }, { &SDK_ROOM } },
};

static bool seed_holds(const sdk_rule_t *r, const sdk_build_t *b,
    uint64_t seed)
{
    uint32_t types;
    uint32_t tables;
    uint32_t len;
    const char *fault;

    make_world(seed);
    if (r->call == value_call)
        make_values(&types, &tables);
    for (uint32_t i = 0; i < SDK_CALLS; i++) {
        fault = r->call(b, &len);
        if (fault) {
            printf("seed %llu, input %u (length %u): %s\n",
                (unsigned long long)seed, i, len, fault);
            return (false);
        }
    }
    return (true);
}

/*
** A row gives a rule, then a cut or none: "arena" runs the headers as they
** are, and "arena-lend" the build with the cut lend.
*/
static int run(int argc, char **argv)
{
    char *cut = argc > 1 ? strchr(argv[1], '-') : nullptr;
    size_t n = argc > 1 ? (cut ? (size_t)(cut - argv[1]) : strlen(argv[1]))
        : 0;
    const sdk_rule_t *r = nullptr;
    const sdk_build_t *b = &SDK_WHOLE;
    uint32_t held = 0;

    for (uint32_t k = 0; k < 4; k++)
        if (n == strlen(RULES[k].name) && !strncmp(argv[1], RULES[k].name, n))
            r = &RULES[k];
    if (r && cut)
        b = nullptr;
    for (uint32_t k = 0; r && cut && k < 4; k++)
        if (r->cuts[k] && !strcmp(cut + 1, r->cuts[k]))
            b = r->builds[k];
    if (!r || !b)
        return (printf("FAIL: give a rule, then a cut or none\n"), 1);
    for (uint64_t seed = 1; seed <= SDK_SEEDS; seed++)
        held += seed_holds(r, b, seed);
    printf("the %s rule %s: %u seeds hold of %u\n", r->name,
        held == SDK_SEEDS ? "held" : "failed", held, SDK_SEEDS);
    return (held == SDK_SEEDS ? 0 : 1);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    return (argc > 1 ? run(argc, argv) : rows_run(run));
}
