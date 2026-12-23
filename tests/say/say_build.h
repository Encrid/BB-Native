/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The calls of one build. Include it after the build of bridge_native_log.h,
** with SAY_BUILD set to the name of the build.
*/
#include "say_rule.h"

static void say(const bridge_api_t *api, uint32_t level, const char *format,
    const char *s, uint32_t u, int d)
{
    bridge_native_say(api, level, format, s, u, d);
}

static void wide(const bridge_api_t *api, uint32_t level, const wchar_t *w)
{
    bridge_native_say(api, level, "%ls", w);
}

static void log_line(const bridge_api_t *api, uint32_t level,
    const char *text, uint32_t len, uint32_t a0, uint32_t a1)
{
    bridge_line_t line = { text, len, a0, a1 };

    bridge_native_log(api, level, &line);
}

const say_build_t SAY_BUILD = { SAY_NAME, say, wide, log_line };
