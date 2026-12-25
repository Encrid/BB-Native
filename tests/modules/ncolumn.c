/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"
#include "game.h"

    #define COLUMN_ROWS 8u

BRIDGE_MODULE;

static uint32_t spot;
static uint32_t copying;
static uint32_t looking;
static int64_t probe;

BRIDGE_FUNC(copy)
{
    uint64_t room[2];

    bridge_native_column_get(BRIDGE_NATIVE_SELF, &(bridge_native_column_t){
        spot, BRIDGE_SPAN_TABLE(copying, 0), 0, 1, 4, probe == 11 ? 8 : 4 },
        room);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "check passed", (uint32_t)probe, 0);
    return (0);
}

BRIDGE_FUNC(look)
{
    uint32_t table = BRIDGE_SPAN_TABLE(looking, 0);
    uint32_t rows = BRIDGE_ROWS(table);
    uint32_t x = 0;
    uint32_t y = 0;
    uint32_t r = 0;

    while (r < rows) {
        x += (uint32_t)BRIDGE_GET(position_t, x, spot, table, r);
        y += (uint32_t)BRIDGE_GET(position_t, y, spot, table, r);
        r++;
    }
    BRIDGE_LOG(BRIDGE_LOG_INFO, "look", x, y);
    return (0);
}

static void declare_all(void)
{
    bridge_term_t term = { 0, BRIDGE_WRITE, BRIDGE_AND, 0 };

    spot = BRIDGE_COMPONENT("game:Spot", position_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    term.slot = spot;
    copying = BRIDGE_ADD_SYSTEM("copy", "copy", &term, 1, nullptr, 0,
        nullptr, 0);
    term.access = BRIDGE_READ;
    looking = BRIDGE_ADD_SYSTEM("look", "look", &term, 1, nullptr, 0,
        nullptr, 0);
}

static void spawn_all(void)
{
    uint32_t i = 0;
    position_t p;
    uint64_t id;

    while (i < COLUMN_ROWS) {
        p = (position_t){ (float)(i + 1), (float)(100 * (i + 1)) };
        id = BRIDGE_SPAWN();
        BRIDGE_ATTACH(id, spot, p);
        i++;
    }
}

BRIDGE_FUNC(init)
{
    uint64_t room[16];
    bridge_given_copy_t c = { room, sizeof(room), 0, 0 };
    const bridge_given_t *g;

    declare_all();
    BRIDGE_COPY_GIVEN(&c);
    g = BRIDGE_FIND_GIVEN(&c, "probe");
    probe = g && g->kind == BRIDGE_GIVEN_INT ? g->v.i : 0;
    spawn_all();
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
