/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#undef backend_get_capabilities

#include "native_inside.h"

BACKEND_EXPORT enum backend_capability native_stated_capabilities(
    backend_t *b);

/*
** The build bridge_native_nocopy renames the backend_get_capabilities of
** src/native_backend.c to native_stated_capabilities. This one gives its
** capabilities with no BACKEND_COPY, so Bridge refuses a split above 1.
*/
BACKEND_EXPORT enum backend_capability backend_get_capabilities(backend_t *b)
{
    return ((enum backend_capability)(native_stated_capabilities(b)
        & ~BACKEND_COPY));
}
