/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "native_inside.h"

static bool native_knows_header(const uint8_t *private_base, uint64_t len,
    backend_err_t *err)
{
    uint32_t size = 0;
    uint32_t needs = sizeof(bridge_header_t);

    if (private_base && len >= needs)
        memcpy(&size, private_base + offsetof(bridge_header_t, size),
            sizeof(size));
    needs = size == BRIDGE_HEADER_SPLIT ? BRIDGE_HEADER_SPLIT : needs;
    if (size == needs && len >= needs)
        return (true);
    if (private_base && len < needs)
        snprintf(err->text, sizeof(err->text), "the private memory has %llu "
            "bytes, and its header needs %u", (unsigned long long)len, needs);
    else if (!private_base)
        snprintf(err->text, sizeof(err->text), "the instance has no private "
            "memory, so it has no header");
    else
        snprintf(err->text, sizeof(err->text), "the header has %u bytes, "
            "and this backend knows only a header of %u or %u", size,
            (uint32_t)sizeof(bridge_header_t), BRIDGE_HEADER_SPLIT);
    return (false);
}

static bool native_take_memory(backend_instance_t *i,
    const backend_memory_import_t *given, backend_err_t *err)
{
    uint8_t **base = !strcmp(given->field, BRIDGE_SHARED)
        ? &i->api.shared_base : !strcmp(given->field, BRIDGE_PRIVATE)
        ? &i->api.private_base : nullptr;

    if (!base)
        return (true);
    if (!strcmp(given->ns, BRIDGE_NAMESPACE) && !*base) {
        *base = given->memory->ptr;
        i->private_len = base == &i->api.private_base
            ? given->memory->len : i->private_len;
        return (true);
    }
    if (strcmp(given->ns, BRIDGE_NAMESPACE))
        snprintf(err->text, sizeof(err->text), "cannot give a module the "
            "memory it imports: the memory '%s' is of '%s', not of '%s'",
            given->field, given->ns, BRIDGE_NAMESPACE);
    else
        snprintf(err->text, sizeof(err->text), "cannot give a module the "
            "memory it imports: the memory '%s' comes 2 times", given->field);
    return (false);
}

BACKEND_EXPORT backend_instance_t *instance_create(backend_module_t *m,
    const backend_memory_import_t *memories, uint32_t count,
    backend_err_t *err)
{
    backend_instance_t *i = native_allocate(sizeof(*i),
        "an instance of an image", err);
    uint32_t k = 0;

    if (!i)
        return (nullptr);
    i->m = m;
    native_fill_api(&i->api);
    while (k < count && native_take_memory(i, &memories[k], err))
        k++;
    if (k == count && native_knows_header(i->api.private_base,
            i->private_len, err))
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
