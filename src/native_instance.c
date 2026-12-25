/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "native_inside.h"

#if defined(NATIVE_CUT_COPIED) && !defined(NATIVE_TEST_BUILD)
    #error NATIVE_CUT_* is for the test build of BB-Native only
#endif
#ifdef NATIVE_CUT_COPIED
constexpr bool NATIVE_REFUSE_COPY = true;
#else
constexpr bool NATIVE_REFUSE_COPY = false;
#endif
constexpr char NATIVE_COPY_CUT[] = "the cut refuses the copy";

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
    const backend_instance_t *from, backend_err_t *err)
{
    if (NATIVE_REFUSE_COPY) {
        snprintf(err->text, sizeof(err->text), "%s", NATIVE_COPY_CUT);
        return (1);
    }
    to->api.started = from->api.started;
    return (0);
}
