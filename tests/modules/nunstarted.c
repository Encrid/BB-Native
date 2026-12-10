/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"

BRIDGE_MODULE;

#if START
BRIDGE_FUNC(init)
{
    BRIDGE_ADD_SYSTEM("tell", "update", nullptr, 0, nullptr, 0, nullptr, 0);
    return (0);
}
#else
BRIDGE_NATIVE(init)
{
    BRIDGE_NATIVE_ADD_SYSTEM(api, "tell", "update", nullptr, 0, nullptr, 0,
        nullptr, 0);
    return (0);
}
#endif

BRIDGE_FUNC(tell)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "unstarted told", 1, 0);
    return (0);
}

BRIDGE_FUNC(reload)
{
    return (0);
}

BRIDGE_FUNC(shutdown)
{
    return (0);
}
