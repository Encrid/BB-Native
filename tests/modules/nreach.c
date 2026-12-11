/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"
#include "game.h"

BRIDGE_MODULE;

static uint32_t spot;
static uint32_t mark;
static uint32_t lit;
static uint32_t dir;
static uint64_t made;
static uint32_t kept;

static void tell_given(void)
{
    uint64_t room[64];
    bridge_given_copy_t c = { room, sizeof(room), 0, 0 };
    bridge_given_copy_t small = { room, 8, 0, 0 };
    uint32_t size = BRIDGE_COPY_GIVEN(&c);

    BRIDGE_LOG(BRIDGE_LOG_INFO, "nreach given", size, c.count);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "nreach blank",
        BRIDGE_FIND_GIVEN(&c, "") != nullptr, 0);
    size = BRIDGE_COPY_GIVEN(&small);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "nreach small", size, small.count);
}

static void tell_described(void)
{
    uint64_t room[64];
    bridge_ask_t a = { "", 0, 0, room, sizeof(room), 0 };
    bridge_ask_t small = { "", 0, 0, room, 8, 0 };
    uint32_t size = BRIDGE_COPY_DESCRIPTION(&a);

    BRIDGE_LOG(BRIDGE_LOG_INFO, "nreach described", size,
        BRIDGE_COPY_DESCRIPTION(&small));
}

static uint32_t tell_has(void)
{
    uint64_t far = ((uint64_t)1 << 32) | 0xFFFFFFF0u;
    uint32_t has = BRIDGE_HAS(1000, made) ? 1u : 0u;

    has += BRIDGE_HAS(dir, far) ? 10u : 0u;
    has += BRIDGE_HAS(spot, made) ? 100u : 0u;
    has += BRIDGE_HAS(dir, made) ? 1000u : 0u;
    BRIDGE_LOG(BRIDGE_LOG_INFO, "nreach has", has, 0);
    return (has);
}

BRIDGE_FUNC(look)
{
    const bridge_api_t *api = BRIDGE_NATIVE_SELF;
    uint64_t at = BRIDGE_LOCATION(made);
    uint32_t owned;

    if (tell_has() < 1000)
        return (0);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "nreach cells",
        BRIDGE_GET_ID(marked_t, by, dir, made),
        BRIDGE_GET(marked_t, by, lit, BRIDGE_LOCATION_TABLE(at),
            BRIDGE_LOCATION_ROW(at)));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "nreach index",
        BRIDGE_LOCATION(0xFFFFFFF0u) == UINT64_MAX, BRIDGE_IS_ALIVE(0));
    owned = bridge_native_is_owned(api, kept, 16) ? 1u : 0u;
    owned += bridge_native_is_owned(api, kept, 1u << 30) ? 10u : 0u;
    owned += bridge_native_is_owned(api, 0, 1) ? 100u : 0u;
    BRIDGE_COPY_TO_SHARED(kept, &owned, 0);
    BRIDGE_COPY_FROM_SHARED(&owned, kept, 0);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "nreach owned", owned, 0);
    tell_described();
    return (0);
}

static void declare_all(void)
{
    bridge_term_t terms[3] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 },
        { 0, BRIDGE_READ, BRIDGE_OPTIONAL, 0 },
        { 0, BRIDGE_READ, BRIDGE_OPTIONAL, 0 }};

    spot = BRIDGE_COMPONENT("game:Spot", position_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    mark = BRIDGE_COMPONENT("game:Mark", marked_t, BRIDGE_DELETE,
        BRIDGE_SPARSE_SET, BRIDGE_ON_DESTROY_REMOVE);
    lit = BRIDGE_COMPONENT("game:Lit", marked_t, BRIDGE_DELETE,
        BRIDGE_TOGGLE, BRIDGE_ON_DESTROY_REMOVE);
    dir = BRIDGE_COMPONENT("game:Dir", marked_t, BRIDGE_DELETE,
        BRIDGE_DIRECT_INDEXED, BRIDGE_ON_DESTROY_REMOVE);
    terms[0].slot = spot;
    terms[1].slot = lit;
    terms[2].slot = dir;
    BRIDGE_ADD_SYSTEM("look", "update", terms, 3, nullptr, 0, nullptr, 0);
}

BRIDGE_FUNC(init)
{
    position_t p = { 1.0f, 2.0f };
    marked_t m = { 5 };
    marked_t l = { 3 };
    marked_t d = { DIR };

    declare_all();
    tell_given();
    made = BRIDGE_SPAWN();
    BRIDGE_ATTACH(made, spot, p);
    BRIDGE_ATTACH(made, mark, m);
    BRIDGE_ATTACH(made, lit, l);
    if (DIR)
        BRIDGE_ATTACH(made, dir, d);
    kept = BRIDGE_ALLOC(16);
    return (0);
}

BRIDGE_FUNC(reload)
{
    declare_all();
    return (0);
}

BRIDGE_FUNC(shutdown)
{
    return (0);
}
