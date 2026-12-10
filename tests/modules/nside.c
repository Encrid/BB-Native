/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "bridge_native.h"

static const bridge_api_t *seen;
static uint32_t count;

static uint32_t get_live(void)
{
    const char *live = getenv("NSIDE_LIVE");

    return (live ? (uint32_t)atoi(live) : 0u);
}

static void set_live(uint32_t live)
{
    char text[2] = { (char)('0' + live % 10u), 0 };

#ifdef _WIN32
    (void)_putenv_s("NSIDE_LIVE", text);
#else
    (void)setenv("NSIDE_LIVE", text, 1);
#endif
}

static void say_side(const char *text, uint32_t len, uint64_t a0, uint64_t a1)
{
    bridge_line_t line = { text, len, a0, a1 };

    bridge_native_log(seen, BRIDGE_LOG_INFO, &line);
}

BRIDGE_NATIVE(say)
{
    count++;
    say_side("side", 4, SIDE, count);
    return (api != seen);
}

BRIDGE_NATIVE(init)
{
    int none = 0;

    seen = api;
    set_live(get_live() + 1u);
    BRIDGE_NATIVE_ADD_SYSTEM(api, "say", "update", &none, 0, nullptr, 0,
        nullptr, 0);
    return (0);
}

BRIDGE_NATIVE(reload)
{
    bool fresh = !seen && !count;

    seen = api;
    say_side("side reload", 11, SIDE, fresh * 10u + get_live());
    if (SIDE == 9)
        return (1);
    return (bridge_init(api));
}

BRIDGE_NATIVE(shutdown)
{
    say_side("side shutdown", 13, SIDE, (api == seen) * 1000u + count);
    set_live(get_live() - 1u);
    return (0);
}
