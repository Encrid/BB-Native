/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "bridge_native.h"
#include "game.h"

#ifndef BREAK_CHANGES
    #define BREAK_CHANGES 0
#endif
#ifndef BREAK_ATTACH_VALUE
    #define BREAK_ATTACH_VALUE 0
#endif
#ifndef BREAK_READER
    #define BREAK_READER 0
#endif
#ifndef BREAK_READS
    #define BREAK_READS 0
#endif
#ifndef BREAK_WRITES
    #define BREAK_WRITES 0
#endif
#ifndef BREAK_ALLOC
    #define BREAK_ALLOC 0
#endif
#ifndef BREAK_KEPT
    #define BREAK_KEPT 0
#endif
#ifndef BREAK_FORBIDDEN
    #define BREAK_FORBIDDEN 0
#endif
#ifndef BREAK_POINTER
    #define BREAK_POINTER 0
#endif

static uint32_t position;
static uint32_t marked;
static uint32_t settings;
static uint32_t flag;
static uint64_t walked = 1;
static const position_t *kept;

static void touch(void)
{
}

static void (*const CALLS[1])(void) = { touch };

static position_t *find_position(const bridge_api_t *api, uint64_t id)
{
    uint32_t at = bridge_native_find_value(api, id, position);

    return (at ? (position_t *)(api->shared_base + at) : nullptr);
}

static void attach_mark(const bridge_api_t *api, uint64_t id)
{
    marked_t mark = { 1 };
    const marked_t *by = &mark;

    if (BREAK_ATTACH_VALUE)
        BRIDGE_NATIVE_ATTACH(api, id, marked, by);
    else
        BRIDGE_NATIVE_ATTACH(api, id, marked, mark);
    api->attach(api, id, BREAK_CHANGES ? position : flag, BRIDGE_ZEROED);
}

static void read_others(const bridge_api_t *api, uint64_t id)
{
    if (BREAK_READER)
        bridge_native_find_value(api, 0, settings);
    else
        bridge_native_get_single(api, settings);
    if (BREAK_READS)
        bridge_native_find_value(api, id, marked);
}

BRIDGE_NATIVE(walk)
{
    position_t *p = find_position(api, walked);

    if (!p)
        return (0);
    p->x += 1.0f;
    if (BREAK_KEPT)
        kept = p;
    if (BREAK_ALLOC)
        api->alloc(api, 8);
    if (BREAK_FORBIDDEN)
        abort();
    if (BREAK_POINTER)
        CALLS[walked % 1]();
    attach_mark(api, walked);
    read_others(api, walked);
    return (0);
}

static void add_walk(const bridge_api_t *api)
{
    bridge_term_t terms[2] = {
        { position, BREAK_WRITES ? BRIDGE_READ : BRIDGE_WRITE, BRIDGE_AND, 0 },
        { settings, BRIDGE_READ, BRIDGE_OPTIONAL, 0 }};
    const uint32_t changes[2] = { marked, flag };

    BRIDGE_NATIVE_ADD_SYSTEM(api, "walk", "update", terms, 2, changes, 2,
        nullptr, 0);
}

BRIDGE_NATIVE(init)
{
    position = BRIDGE_NATIVE_COMPONENT(api, "game:Position", position_t,
        BRIDGE_STRIP, BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    marked = BRIDGE_NATIVE_COMPONENT(api, "game:Marked", marked_t,
        BRIDGE_STRIP, BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    settings = BRIDGE_NATIVE_COMPONENT(api, "game:Settings", marked_t,
        BRIDGE_STRIP, BRIDGE_SINGLETON, BRIDGE_ON_DESTROY_REMOVE);
    flag = BRIDGE_NATIVE_DECLARE_TAG(api, "game:Flag", BRIDGE_STRIP,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    add_walk(api);
    return (0);
}
