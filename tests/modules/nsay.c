/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_native.h"
#include "native_idle.h"

BRIDGE_NATIVE(values)
{
    bridge_native_say(api, BRIDGE_LOG_WARN, "%s has %u rows and %d left",
        "look", 6u, -2);
    return (0);
}

BRIDGE_NATIVE(init)
{
    int none = 0;

    BRIDGE_NATIVE_ADD_SYSTEM(api, "values", "lines", &none, 0, nullptr, 0,
        nullptr, 0);
    return (0);
}
