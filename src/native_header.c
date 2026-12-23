/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "native_inside.h"

#if (defined(NATIVE_CUT_LENGTH) || defined(NATIVE_CUT_HEADER_SIZE)) \
    && !defined(NATIVE_TEST_BUILD)
    #error NATIVE_CUT_* is for the test build of BB-Native only
#endif
#ifdef NATIVE_CUT_LENGTH
constexpr bool NATIVE_LONGER = true;
#else
constexpr bool NATIVE_LONGER = false;
#endif
#ifdef NATIVE_CUT_HEADER_SIZE
constexpr bool NATIVE_ANY_HEADER = true;
#else
constexpr bool NATIVE_ANY_HEADER = false;
#endif

static bool refuse_header(uint64_t len, uint32_t size, uint32_t needs,
    backend_err_t *err)
{
    if (!needs)
        snprintf(err->text, sizeof(err->text), "the instance has no private "
            "memory, so it has no header");
    else if (len < needs)
        snprintf(err->text, sizeof(err->text), "the private memory has %llu "
            "bytes, and its header needs %u", (unsigned long long)len, needs);
    else
        snprintf(err->text, sizeof(err->text), "the header has %u bytes, "
            "and this backend knows only a header of %u or %u", size,
            (uint32_t)sizeof(bridge_header_t), BRIDGE_HEADER_SPLIT);
    return (false);
}

static bool refuse_memory(const backend_memory_import_t *given,
    backend_err_t *err)
{
    if (!given->memory)
        snprintf(err->text, sizeof(err->text), "%s: the memory '%s' is null",
            NATIVE_GIVE, given->field);
    else if (strcmp(given->ns, BRIDGE_NAMESPACE))
        snprintf(err->text, sizeof(err->text), "%s: the memory '%s' is of "
            "'%s', not of '%s'", NATIVE_GIVE, given->field, given->ns,
            BRIDGE_NAMESPACE);
    else
        snprintf(err->text, sizeof(err->text), "%s: the memory '%s' comes 2 "
            "times", NATIVE_GIVE, given->field);
    return (false);
}

bool native_knows_header(const backend_memory_import_t *given,
    backend_err_t *err)
{
    const backend_memory_t *p = given ? given->memory : nullptr;
    uint64_t len = p ? p->len : 0;
    uint32_t size = 0;
    uint32_t needs = sizeof(bridge_header_t);

    if (given && !p)
        return (refuse_memory(given, err));
    if (NATIVE_LONGER && p)
        len = UINT64_MAX;
    if (p && len >= needs)
        memcpy(&size, (const uint8_t *)p->ptr
            + offsetof(bridge_header_t, size), sizeof(size));
    needs = size == BRIDGE_HEADER_SPLIT ? BRIDGE_HEADER_SPLIT : needs;
    if (p && (NATIVE_ANY_HEADER || size == needs) && len >= needs)
        return (true);
    return (refuse_header(len, size, p ? needs : 0, err));
}

bool native_take_memory(backend_instance_t *i,
    const backend_memory_import_t *given, backend_err_t *err)
{
    uint8_t **base = !strcmp(given->field, BRIDGE_SHARED)
        ? &i->api.shared_base : !strcmp(given->field, BRIDGE_PRIVATE)
        ? &i->api.private_base : nullptr;

    if (!base)
        return (true);
    if (given->memory && !strcmp(given->ns, BRIDGE_NAMESPACE) && !*base) {
        *base = given->memory->ptr;
        return (true);
    }
    return (refuse_memory(given, err));
}
