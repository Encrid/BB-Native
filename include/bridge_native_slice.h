/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_NATIVE_SLICE_H
    #define BRIDGE_NATIVE_SLICE_H

    #include "bridge_native_api.h"

    #if (defined(BRIDGE_NATIVE_TEST_CUT_SIZE) \
        || defined(BRIDGE_NATIVE_TEST_CUT_EMPTY) \
        || defined(BRIDGE_NATIVE_TEST_CUT_BOUND)) \
        && !defined(BRIDGE_NATIVE_TEST_BUILD)
        #error BRIDGE_NATIVE_TEST_CUT_* is for the test build of BB-Native only
    #endif

    #ifdef BRIDGE_NATIVE_TEST_CUT_SIZE
constexpr bool BRIDGE_NATIVE_SIZE_CUT = true;
    #else
constexpr bool BRIDGE_NATIVE_SIZE_CUT = false;
    #endif
    #ifdef BRIDGE_NATIVE_TEST_CUT_EMPTY
constexpr bool BRIDGE_NATIVE_EMPTY_CUT = true;
    #else
constexpr bool BRIDGE_NATIVE_EMPTY_CUT = false;
    #endif
    #ifdef BRIDGE_NATIVE_TEST_CUT_BOUND
constexpr bool BRIDGE_NATIVE_BOUND_CUT = true;
    #else
constexpr bool BRIDGE_NATIVE_BOUND_CUT = false;
    #endif

static inline bridge_slice_t bridge_native_get_slice(const bridge_api_t *api)
{
    bridge_slice_t s = { 0, 1 };
    bridge_slice_t none = { 0, BRIDGE_NATIVE_EMPTY_CUT ? 1u : 0u };
    uint32_t size = bridge_native_get_header(api)->size;

    if (size == BRIDGE_HEADER_SPLIT || BRIDGE_NATIVE_SIZE_CUT)
        memcpy(&s, api->private_base + BRIDGE_SLICE_AT, sizeof(s));
    if (!s.slices || (s.slice >= s.slices && !BRIDGE_NATIVE_BOUND_CUT))
        return (none);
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
