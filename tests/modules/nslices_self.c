/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdatomic.h>

#include "bridge_module.h"
#include "game.h"

BRIDGE_MODULE;

static uint32_t weight;
static atomic_uint arrived;

#if PLAIN
static const bridge_api_t *plain;
    #define TEST_SELF plain
#else
    #define TEST_SELF BRIDGE_NATIVE_SELF
#endif

/*
** Each slice reads its slice through the table, waits until the other slice
** has started too, and reads it again. With a table of each thread, both
** reads give the slice of the call. With one global table, as PLAIN keeps it,
** the slice that started first reads the table of the other one.
*/
BRIDGE_FUNC(walk)
{
    uint32_t before;
    uint64_t spins = 0;

#if PLAIN
    plain = BRIDGE_NATIVE_SELF;
#endif
    before = bridge_native_get_slice(TEST_SELF).slice;
    atomic_fetch_add(&arrived, 1u);
    while (atomic_load(&arrived) < 2u && spins < 400000000u)
        spins++;
    if (atomic_load(&arrived) < 2u)
        BRIDGE_LOG(BRIDGE_LOG_INFO, "self alone", before, 0);
    else
        BRIDGE_LOG(BRIDGE_LOG_INFO, "self of slice", before,
            bridge_native_get_slice(TEST_SELF).slice);
    return (0);
}

BRIDGE_FUNC(act)
{
    marked_t v = { 1 };

    atomic_store(&arrived, 0u);
    for (uint32_t i = 0; i < 4; i++)
        BRIDGE_ATTACH(BRIDGE_SPAWN(), weight, v);
    return (0);
}

BRIDGE_FUNC(init)
{
    bridge_term_t heavy[1] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 }};

    weight = BRIDGE_COMPONENT("game:Weight", marked_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    heavy[0].slot = weight;
    (void)BRIDGE_ADD_SYSTEM("act", "act", nullptr, 0, &weight, 1, nullptr, 0);
    (void)BRIDGE_ADD_SYSTEM_AS("walk", "walk", heavy, 1, nullptr, 0, nullptr,
        0, BRIDGE_IDLE_RUN, BRIDGE_RUN_SPLIT);
    return (0);
}

BRIDGE_FUNC(reload)
{
    return (0);
}

BRIDGE_FUNC(shutdown)
{
    return (0);
}
