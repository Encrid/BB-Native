/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_NATIVE_REMOVED_H
    #define BRIDGE_NATIVE_REMOVED_H

    #include <string.h>

    #include "bridge_native_reach.h"

typedef struct {
    uint32_t observer;
    uint32_t i;
    const bridge_term_t *terms;
    uint32_t count;
} bridge_native_removed_t;

static inline uint32_t bridge_native_get_removed(const bridge_api_t *api,
    const bridge_native_removed_t *r, uint32_t k)
{
    uint32_t at = bridge_native_get_trigger(api, r->observer, r->i)->removed;

    if (!at || k >= r->count)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_REMOVED);
    return (at);
}

static inline bool bridge_native_removed_has(const bridge_api_t *api,
    const bridge_native_removed_t *r, uint32_t k)
{
    uint32_t at = bridge_native_get_removed(api, r, k);
    uint64_t word;

    memcpy(&word, api->private_base + at + k / 64u * 8u, 8);
    return ((word >> (k % 64u)) & 1u);
}

static inline uint32_t bridge_native_term_bytes(const bridge_api_t *api,
    const bridge_term_t *t)
{
    const bridge_header_t *h = bridge_native_get_header(api);

    if (t->slot >= h->types)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_SLOT);
    if ((1u << t->oper) & (1u << BRIDGE_NOT | 1u << BRIDGE_TARGET_NOT))
        return (0);
    return (bridge_native_get_own(api, h->stride, t->slot));
}

static inline const void *bridge_native_removed_value(
    const bridge_api_t *api, const bridge_native_removed_t *r, uint32_t k,
    uint32_t size)
{
    uint32_t at = bridge_native_get_removed(api, r, k);
    uint32_t off = (r->count + 63u) / 64u * 8u;

    for (uint32_t j = 0; j < k; j++)
        off = ((off + 7u) & ~7u) + bridge_native_term_bytes(api, r->terms + j);
    if (bridge_native_term_bytes(api, r->terms + k) != size)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_SIZE);
    return (api->private_base + at + ((off + 7u) & ~7u));
}

#endif
