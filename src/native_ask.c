/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "native_inside.h"

uint32_t native_describe(const bridge_api_t *api, uint32_t at)
{
    uint64_t args[1] = { at };

    return ((uint32_t)native_enter(api, NATIVE_DESCRIBE, args));
}

uint32_t native_find(const bridge_api_t *api, uint32_t at)
{
    uint64_t args[1] = { at };

    if (!native_get_instance(api)->fns[NATIVE_FIND])
        native_fail(api, BRIDGE_NATIVE_CHECK_FIND);
    return ((uint32_t)native_enter(api, NATIVE_FIND, args));
}

uint32_t native_queued(const bridge_api_t *api, uint32_t out, uint32_t len)
{
    uint64_t args[2] = { out, len };

    if (!native_get_instance(api)->fns[NATIVE_QUEUED])
        native_fail(api, BRIDGE_NATIVE_CHECK_QUEUED);
    return ((uint32_t)native_enter(api, NATIVE_QUEUED, args));
}

uint32_t native_holders(const bridge_api_t *api, uint32_t at)
{
    uint64_t args[1] = { at };

    if (!native_get_instance(api)->fns[NATIVE_HOLDERS])
        native_fail(api, BRIDGE_NATIVE_CHECK_HOLDERS);
    return ((uint32_t)native_enter(api, NATIVE_HOLDERS, args));
}

uint32_t native_clone(const bridge_api_t *api, uint32_t at)
{
    uint64_t args[1] = { at };

    if (!native_get_instance(api)->fns[NATIVE_CLONE])
        native_fail(api, BRIDGE_NATIVE_CHECK_CLONE);
    return ((uint32_t)native_enter(api, NATIVE_CLONE, args));
}
