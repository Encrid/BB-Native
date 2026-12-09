/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "nlook.h"

static void walk(const bridge_api_t *api)
{
    const bridge_description_t *d;
    uint32_t i = 0;

    d = bridge_native_describe(api, nullptr, 0, i);
    while (d) {
        bridge_native_say(api, BRIDGE_LOG_INFO, "listed %u %.*s", i,
            (int)d->declaration.name_len, (const char *)
            bridge_native_get_private(api, d->declaration.name));
        i++;
        d = bridge_native_describe(api, nullptr, 0, i);
    }
    bridge_native_say(api, BRIDGE_LOG_INFO, "end %u", i);
}

static void look_full(const bridge_api_t *api)
{
    bridge_header_t *h = bridge_native_get_header(api);
    uint32_t used = h->scratch_used;
    const bridge_description_t *d;

    if (!FULL)
        return;
    bridge_native_take(api, h->scratch_len - bridge_native_get_free(h)
        - FULL);
    d = bridge_native_describe(api, "kind:body_t", 11, 0);
    h->scratch_used = used;
    bridge_native_say(api, BRIDGE_LOG_INFO, "full %u %u", FULL, d != nullptr);
}

static void look_name(const bridge_api_t *api, const char *name)
{
    const bridge_description_t *d = bridge_native_describe(api, name,
        (uint32_t)strlen(name), 0);

    bridge_native_say(api, BRIDGE_LOG_INFO, "named %s %u", name,
        d != nullptr);
    if (d)
        look_tell(api, d);
}

BRIDGE_NATIVE(init)
{
    int none = 0;

    look_full(api);
    walk(api);
    look_name(api, "kind:body_t");
    look_name(api, "kind:team_t");
    look_name(api, "kind:flags_t");
    look_short(api);
    look_edges(api);
    BRIDGE_NATIVE_ADD_SYSTEM(api, "again", "update", &none, 0, nullptr, 0,
        nullptr, 0);
    return (0);
}

BRIDGE_NATIVE(again)
{
    const bridge_description_t *d = bridge_native_describe(api,
        "kind:body_t", 11, 0);

    if (!d)
        bridge_native_say(api, BRIDGE_LOG_INFO, "again kind:body_t 0");
    else
        bridge_native_say(api, BRIDGE_LOG_INFO, "again kind:body_t size %u "
            "fields %u", d->declaration.size, d->field_count);
    return (0);
}
