/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "nsplit.h"

BRIDGE_MODULE;

uint32_t nsplit_told = TOLD;

BRIDGE_FUNC(init)
{
    BRIDGE_ADD_SYSTEM("tell", "update", nullptr, 0, nullptr, 0, nullptr, 0);
    return (0);
}

BRIDGE_FUNC(reload)
{
    BRIDGE_ADD_SYSTEM("tell", "update", nullptr, 0, nullptr, 0, nullptr, 0);
    return (0);
}

BRIDGE_FUNC(shutdown)
{
    return (0);
}
