/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "native_inside.h"

void native_send(const bridge_api_t *api, uint32_t slot, uint32_t ptr)
{
    uint64_t args[2] = { slot, ptr };

    if (!native_get_instance(api)->fns[NATIVE_SEND])
        native_fail(api, BRIDGE_NATIVE_CHECK_SEND);
    native_enter(api, NATIVE_SEND, args);
}
