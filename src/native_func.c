/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "native_inside.h"

#if defined(NATIVE_CUT_NESTED) && !defined(NATIVE_TEST_BUILD)
    #error NATIVE_CUT_* is for the test build of BB-Native only
#endif
#ifdef NATIVE_CUT_NESTED
constexpr bool NATIVE_NESTED_LEAKS = true;
#else
constexpr bool NATIVE_NESTED_LEAKS = false;
#endif

static const char *const NATIVE_ENTRY_NAMES[NATIVE_ENTRIES] = {
    "declare",
    "add_system",
    "observe",
    "spawn",
    "destroy",
    "attach",
    "detach",
    "alloc",
    "describe",
    "find",
    "queued",
    "holders",
    "clone",
    "resize",
    "send"
};

BACKEND_EXPORT int define_func(backend_instance_t *i,
    const backend_entry_t *entry, backend_err_t *err)
{
    uint32_t k = 0;

    while (k < NATIVE_ENTRIES && strcmp(entry->field, NATIVE_ENTRY_NAMES[k]))
        k++;
    if (k == NATIVE_ENTRIES || strcmp(entry->ns, BRIDGE_NAMESPACE)) {
        snprintf(err->text, sizeof(err->text), "the native SDK has no entry "
            "'%.100s'", entry->field);
        return (-1);
    }
    i->fns[k] = entry->fn;
    i->uds[k] = entry->ud;
    return (0);
}

BACKEND_EXPORT backend_func_t *instance_get_func(backend_instance_t *i,
    const char *name, backend_err_t *err)
{
    char symbol[160];
    backend_func_t *f;
    void *fn;

    snprintf(symbol, sizeof(symbol), "bridge_%.150s", name);
    fn = os_lib_get_symbol(i->m->lib, symbol);
    if (!fn) {
        snprintf(err->text, sizeof(err->text), "no exported function '%s'",
            symbol);
        return (nullptr);
    }
    f = native_allocate(sizeof(*f), "a function of an instance", err);
    if (!f)
        return (nullptr);
    f->instance = i;
    f->fn = (int (*)(const bridge_api_t *))fn;
    f->next = i->funcs;
    i->funcs = f;
    return (f);
}

BACKEND_EXPORT int call(backend_func_t *f, int32_t *status, backend_err_t *err)
{
    backend_instance_t *i = f->instance;
    uint64_t before = i->calling;
    jmp_buf *outer = i->jump;
    uint32_t failed = atomic_exchange(&i->failed, 0);
    int refused = i->refused;
    jmp_buf jump;

    i->calling = os_get_thread_id();
    i->refused = 0;
    i->jump = &jump;
    if (!NATIVE_SET_JUMP(jump))
        *status = f->fn(&i->api);
    i->jump = outer;
    i->calling = before;
    if (!NATIVE_NESTED_LEAKS)
        i->refused = refused;
    return (native_tell_failed(i, failed, err));
}
