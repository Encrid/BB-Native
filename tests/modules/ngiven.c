/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_native.h"

static const char *get_text(const bridge_api_t *api,
    const bridge_given_value_t *v)
{
    return ((const char *)bridge_native_get_private(api, v->text.at));
}

static void tell_item(const bridge_api_t *api, const char *key,
    uint32_t kind, const bridge_given_value_t *v)
{
    if (kind == BRIDGE_GIVEN_BOOL)
        bridge_native_say(api, BRIDGE_LOG_INFO, "%s b%u", key, (unsigned)v->b);
    if (kind == BRIDGE_GIVEN_INT)
        bridge_native_say(api, BRIDGE_LOG_INFO, "%s i%lld", key,
            (long long)v->i);
    if (kind == BRIDGE_GIVEN_FLOAT)
        bridge_native_say(api, BRIDGE_LOG_INFO, "%s f%g", key, v->f);
    if (kind == BRIDGE_GIVEN_TEXT)
        bridge_native_say(api, BRIDGE_LOG_INFO, "%s t%.*s", key,
            (int)v->text.len, get_text(api, v));
}

static void tell_found(const bridge_api_t *api, const char *key, uint32_t len)
{
    const bridge_given_t *g = bridge_native_find_given(api, key, len);
    const bridge_given_value_t *items;

    if (!g) {
        bridge_native_say(api, BRIDGE_LOG_INFO, "no %.*s", (int)len, key);
        return;
    }
    if (g->kind != BRIDGE_GIVEN_LIST) {
        tell_item(api, "found", g->kind, &g->v);
        return;
    }
    items = bridge_native_get_private(api, g->v.list.at);
    bridge_native_say(api, BRIDGE_LOG_INFO, "list of %u count %u", g->item,
        g->v.list.count);
    for (uint32_t i = 0; i < g->v.list.count; i++)
        tell_item(api, "item", g->item, &items[i]);
}

BRIDGE_NATIVE(init)
{
    uint32_t count = 0;
    const bridge_given_t *list = bridge_native_get_given(api, &count);
    int none = 0;

    bridge_native_say(api, BRIDGE_LOG_INFO, "given %u %u", count,
        list != nullptr);
    tell_found(api, "types", 5);
    tell_found(api, "count", 5);
    tell_found(api, "ratio", 5);
    tell_found(api, "on", 2);
    tell_found(api, "name", 4);
    tell_found(api, "", 0);
    tell_found(api, "nope", 4);
    BRIDGE_NATIVE_ADD_SYSTEM(api, "after", "update", &none, 0, nullptr, 0,
        nullptr, 0);
    return (0);
}

BRIDGE_NATIVE(after)
{
    uint32_t count = 0;
    const bridge_given_t *list = bridge_native_get_given(api, &count);

    bridge_native_say(api, BRIDGE_LOG_INFO, "after %u %u", count,
        list != nullptr);
    return (0);
}
