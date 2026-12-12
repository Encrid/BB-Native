/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "native_inside.h"

void native_resize(const bridge_api_t *api, uint32_t at)
{
    uint64_t args[1] = { at };

    if (!native_get_instance(api)->fns[NATIVE_RESIZE])
        native_fail(api, BRIDGE_NATIVE_CHECK_RESIZE);
    native_enter(api, NATIVE_RESIZE, args);
}
