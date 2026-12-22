/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#undef backend_get_capabilities
#undef instance_copy

#include <stdio.h>

#include "native_inside.h"

#if STUB_COPY

/*
** The build bridge_native_badcopy renames the instance_copy of
** src/native_instance.c to native_kept_copy. This one refuses each copy, so
** Bridge fails the load of a split above 1.
*/
BACKEND_EXPORT int instance_copy([[maybe_unused]] backend_instance_t *to,
    [[maybe_unused]] const backend_instance_t *from, backend_err_t *err)
{
    snprintf(err->text, sizeof(err->text), "the stub refuses the copy");
    return (1);
}

#else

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

#endif
