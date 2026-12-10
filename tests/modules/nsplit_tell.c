/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "nsplit.h"

BRIDGE_FUNC(tell)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "split told", nsplit_told, 0);
    return (0);
}
