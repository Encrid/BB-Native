/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_NATIVE_SLICE_H
    #define BRIDGE_NATIVE_SLICE_H

    #include "bridge_native_api.h"

static inline bridge_slice_t bridge_native_get_slice(const bridge_api_t *api)
{
    bridge_slice_t s = { 0, 1 };

    if (bridge_native_get_header(api)->size == BRIDGE_HEADER_SPLIT)
        memcpy(&s, api->private_base + BRIDGE_SLICE_AT, sizeof(s));
    if (!s.slices || s.slice >= s.slices)
        return ((bridge_slice_t){ 0, 0 });
    return (s);
}

static inline uint32_t bridge_native_slice_first(const bridge_api_t *api,
    uint32_t rows)
{
    bridge_slice_t s = bridge_native_get_slice(api);

    if (!s.slices)
        return (0);
    return ((uint32_t)((uint64_t)rows * s.slice / s.slices));
}

static inline uint32_t bridge_native_slice_end(const bridge_api_t *api,
    uint32_t rows)
{
    bridge_slice_t s = bridge_native_get_slice(api);

    if (!s.slices)
        return (0);
    return ((uint32_t)((uint64_t)rows * (s.slice + 1u) / s.slices));
}

#endif
