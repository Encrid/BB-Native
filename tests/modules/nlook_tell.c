/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "nlook.h"

static const char *get_text(const bridge_api_t *api, uint32_t at)
{
    return (bridge_native_get_private(api, at));
}

static void tell_fields(const bridge_api_t *api,
    const bridge_description_t *d)
{
    const bridge_field_t *f = bridge_native_get_private(api, d->fields);

    for (uint32_t i = 0; i < d->field_count; i++)
        bridge_native_say(api, BRIDGE_LOG_INFO, "field %.*s at %u count %u "
            "kind %u of %.*s", (int)f[i].name_len, get_text(api, f[i].name),
            f[i].offset, f[i].count, (unsigned)f[i].kind, (int)f[i].type_len,
            f[i].type_len ? get_text(api, f[i].type) : "");
}

void look_tell(const bridge_api_t *api, const bridge_description_t *d)
{
    const bridge_declaration_t *dc = &d->declaration;
    const bridge_constant_t *k = bridge_native_get_private(api,
        d->constants);

    bridge_native_say(api, BRIDGE_LOG_INFO, "type %.*s kind %u size %u align "
        "%u fields %u constants %u", (int)dc->name_len,
        get_text(api, dc->name), (unsigned)dc->kind, dc->size, dc->align,
        d->field_count, d->constant_count);
    tell_fields(api, d);
    for (uint32_t i = 0; i < d->constant_count; i++)
        bridge_native_say(api, BRIDGE_LOG_INFO, "constant %.*s %lld",
            (int)k[i].name_len, get_text(api, k[i].name),
            (long long)k[i].value);
}

void look_short(const bridge_api_t *api)
{
    bridge_lookup_t l = { sizeof(bridge_lookup_t),
        bridge_native_put(api, "kind:body_t", 11), 11, 0, 0, 0 };
    uint32_t size;
    uint32_t wrote = 0;

    l.out = bridge_native_take(api, 0);
    size = api->describe(api, BRIDGE_NATIVE_STATE(api, bridge_lookup_t,
        sizeof(bridge_lookup_t), l.name, 11, 0, l.out, 0));
    l.out = bridge_native_take(api, size);
    memset(api->private_base + l.out, 0xab, size);
    l.out_len = size ? size - SHORT : 0;
    api->describe(api, bridge_native_put(api, &l, sizeof(l)));
    for (uint32_t i = 0; i < size; i++)
        wrote |= api->private_base[l.out + i] != 0xab;
    bridge_native_say(api, BRIDGE_LOG_INFO, "short %u %u", size != 0, wrote);
}

void look_edges(const bridge_api_t *api)
{
    bridge_header_t *h = bridge_native_get_header(api);
    uint32_t used = h->scratch_used;
    bridge_lookup_t l = { sizeof(bridge_lookup_t), 0, 0, 0, 0, 0 };
    uint32_t far;

    h->scratch_used = h->scratch_len + EDGE;
    far = bridge_native_take(api, 0);
    h->scratch_used = used;
    bridge_native_say(api, BRIDGE_LOG_INFO, "edges %u %u", far,
        bridge_native_ask(api, &l, EDGE ? UINT32_MAX : 8));
}
