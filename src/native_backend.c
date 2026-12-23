/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>

#include "native_cut_adopt.h"
#include "native_inside.h"

BACKEND_EXPORT void backend_destroy(backend_t *b)
{
    free(b->copies);
    free(b);
}

BACKEND_EXPORT backend_t *backend_create(const backend_setting_t *settings,
    uint32_t count, backend_err_t *err)
{
    backend_t *b = native_allocate(sizeof(backend_t), "the backend", err);

    if (b && native_copies_take(b, settings, count, err)) {
        backend_destroy(b);
        return (nullptr);
    }
    return (b);
}

BACKEND_EXPORT enum backend_capability backend_get_capabilities(
    [[maybe_unused]] backend_t *b)
{
    return (BACKEND_RELOAD | BACKEND_SIDE_BY_SIDE | BACKEND_UNLOAD
        | BACKEND_COPY);
}

BACKEND_EXPORT void memory_get_shape([[maybe_unused]] backend_t *b,
    uint64_t *reservation, uint64_t *guard, uint64_t *granule)
{
    *reservation = 0;
    *guard = 0;
    *granule = 0;
}

BACKEND_EXPORT backend_memory_t *memory_adopt([[maybe_unused]] backend_t *b,
    void *ptr, uint64_t len, backend_err_t *err)
{
    backend_memory_t *m = nullptr;

    if (!ptr && !NATIVE_ANY_BLOCK) {
        snprintf(err->text, sizeof(err->text), "an adopted block has no "
            "address: its pointer is null");
        return (nullptr);
    }
    m = native_allocate(sizeof(*m), "an adopted memory", err);
    if (m)
        *m = (backend_memory_t){ ptr, len };
    return (m);
}
