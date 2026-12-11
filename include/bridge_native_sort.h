/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_NATIVE_SORT_H
    #define BRIDGE_NATIVE_SORT_H

    #include "bridge_native_sort_key.h"

static inline bool bridge_native_is_before(const uint64_t *a,
    const uint64_t *b, bridge_compare_t compare)
{
    int32_t c = compare ? compare(a[1], b[1]) : 0;

    if (c != 0)
        return (c < 0);
    if (a[0] != b[0])
        return (a[0] < b[0]);
    return (a[1] < b[1]);
}

static inline void bridge_native_sift(uint64_t *r, uint32_t at, uint32_t end,
    bridge_compare_t compare)
{
    uint64_t hold[2];
    uint32_t child = at * 2u + 1u;

    while (child < end) {
        if (child + 1u < end && bridge_native_is_before(r + child * 2u,
            r + child * 2u + 2u, compare))
            child++;
        if (!bridge_native_is_before(r + at * 2u, r + child * 2u, compare))
            return;
        memcpy(hold, r + at * 2u, sizeof(hold));
        memcpy(r + at * 2u, r + child * 2u, sizeof(hold));
        memcpy(r + child * 2u, hold, sizeof(hold));
        at = child;
        child = at * 2u + 1u;
    }
}

static inline bridge_sorted_t bridge_native_sort(const bridge_api_t *api,
    uint32_t query, const bridge_sort_key_t *k, bridge_compare_t compare)
{
    bridge_sorted_t s = bridge_native_collect(api, query, k);
    uint64_t *r = (uint64_t *)(api->private_base + s.at);
    uint64_t hold[2];
    uint32_t end = s.count;
    uint32_t at = s.count / 2u;

    while (at > 0)
        bridge_native_sift(r, --at, end, compare);
    while (end > 1) {
        end--;
        memcpy(hold, r, sizeof(hold));
        memcpy(r, r + end * 2u, sizeof(hold));
        memcpy(r + end * 2u, hold, sizeof(hold));
        bridge_native_sift(r, 0, end, compare);
    }
    return (s);
}

static inline uint64_t bridge_native_get_sorted(const bridge_api_t *api,
    bridge_sorted_t s, uint32_t i)
{
    const bridge_header_t *h = bridge_native_get_header(api);
    uint64_t at = (uint64_t)s.at + (uint64_t)i * BRIDGE_SORT_RECORD;
    uint64_t id;

    if (i >= s.count || s.at < h->scratch
        || at + BRIDGE_SORT_RECORD > (uint64_t)h->scratch + h->scratch_len)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_SORTED);
    memcpy(&id, api->private_base + at + 8u, sizeof(id));
    return (id);
}

#endif
