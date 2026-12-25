/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_NATIVE_REACH_H
    #define BRIDGE_NATIVE_REACH_H

    #include "bridge_native_locate.h"
    #include "bridge_native_resolve.h"

static inline bool bridge_native_has(const bridge_api_t *api, uint32_t slot,
    uint64_t id)
{
    const bridge_header_t *h = bridge_native_get_header(api);
    uint32_t kind;
    uint32_t base;

    if (slot >= h->types)
        return (false);
    kind = bridge_native_get_own(api, h->kind, slot);
    base = bridge_native_get_own(api, h->kept, slot);
    if (kind == BRIDGE_SINGLETON)
        return (base != 0);
    if (!bridge_native_is_live(api, id))
        return (false);
    if (kind == BRIDGE_TABLE || kind == BRIDGE_TOGGLE)
        return (bridge_native_find_value(api, id, slot) != 0);
    if (!base)
        return (false);
    if (kind == BRIDGE_SPARSE_SET)
        return (bridge_native_get_shared(api, base, (uint32_t)id) != 0);
    return (bridge_native_is_present(api, base, (uint32_t)id));
}

static inline const bridge_trigger_t *bridge_native_get_trigger(
    const bridge_api_t *api, uint32_t observer, uint32_t i)
{
    const bridge_list_t *list = bridge_native_get_list(api, observer);

    if (i >= list->count)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_TRIGGER);
    return ((const bridge_trigger_t *)(api->private_base + list->at) + i);
}

#endif
