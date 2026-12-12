/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_NATIVE_LIST_ITEM_H
    #define BRIDGE_NATIVE_LIST_ITEM_H

    #include <string.h>

    #include "bridge_native_list.h"

static inline uint32_t bridge_native_list_count(const bridge_api_t *api,
    const bridge_native_cell_t *c)
{
    return (bridge_native_place_list(api, c).count);
}

static inline uint32_t bridge_native_list_room(const bridge_api_t *api,
    const bridge_native_cell_t *c)
{
    return (bridge_native_place_list(api, c).room);
}

static inline void *bridge_native_list_item(const bridge_api_t *api,
    const bridge_native_cell_t *c, uint32_t i)
{
    bridge_native_place_t l = bridge_native_place_list(api, c);

    if (i >= l.room)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_LIST);
    return (api->shared_base + l.items + (size_t)i * l.item);
}

static inline uint32_t bridge_native_text_copy(const bridge_api_t *api,
    const bridge_native_cell_t *c, char *to, uint32_t room)
{
    bridge_native_place_t l = bridge_native_place_list(api, c);

    if (l.count <= room)
        memcpy(to, api->shared_base + l.items, l.count);
    return (l.count);
}

#endif
