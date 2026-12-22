/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "native_inside.h"

BACKEND_EXPORT backend_instance_t *instance_create(backend_module_t *m,
    const backend_memory_import_t *memories, uint32_t count,
    backend_err_t *err)
{
    backend_instance_t *i = native_allocate(sizeof(*i),
        "an instance of an image", err);
    const backend_memory_import_t *given = nullptr;
    uint32_t k = 0;

    if (!i)
        return (nullptr);
    i->m = m;
    native_fill_api(&i->api);
    while (k < count && strcmp(memories[k].field, BRIDGE_PRIVATE))
        k++;
    given = k < count ? &memories[k] : nullptr;
    k = native_knows_header(given, err) ? 0 : count + 1;
    while (k < count && native_take_memory(i, &memories[k], err))
        k++;
    if (k == count)
        return (i);
    free(i);
    return (nullptr);
}

BACKEND_EXPORT void instance_destroy(backend_instance_t *i)
{
    backend_func_t *f = i->funcs;

    while (f) {
        i->funcs = f->next;
        free(f);
        f = i->funcs;
    }
    free(i);
}

BACKEND_EXPORT int instance_copy(backend_instance_t *to,
    const backend_instance_t *from, [[maybe_unused]] backend_err_t *err)
{
    to->api.started = from->api.started;
    return (0);
}
