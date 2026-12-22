/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_native.h"

uint32_t first_row(const bridge_api_t *api)
{
    return (bridge_native_slice_first(api, 10));
}
