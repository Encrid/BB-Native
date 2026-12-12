/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_NATIVE_MESSAGE_H
    #define BRIDGE_NATIVE_MESSAGE_H

    #include "bridge_native_kept.h"
    #include "bridge_native_value.h"

static inline void bridge_native_send(const bridge_api_t *api, uint32_t slot,
    bridge_native_bytes_t value)
{
    const bridge_header_t *h = bridge_native_get_header(api);
    uint32_t stride = value.len;

    if (slot < h->types)
        stride = bridge_native_get_own(api, h->stride, slot);
    if (stride != value.len)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_SIZE);
    api->send(api, slot, bridge_native_lend(api, value.bytes, value.len));
}

static inline const void *bridge_native_get_message(const bridge_api_t *api,
    uint32_t observer, uint32_t i, uint32_t size)
{
    const bridge_list_t *list = bridge_native_get_list(api, observer);

    if (i >= list->count)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_MESSAGE);
    return (api->private_base + list->at + (size_t)i * size);
}

#endif
