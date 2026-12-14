/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "native_inside.h"

static const char *const NATIVE_CHECK_NAMES[BRIDGE_NATIVE_CHECKS] = {
    "an unknown check",
    "a slot past the last type",
    "a write of a type that the module cannot write",
    "a field past the size of the type",
    "a table past the last table",
    "a table without the type",
    "a row past the rows of the table",
    "an id that is not alive",
    "an entity without the type, or a world without the singleton",
    "a type that is not a toggle",
    "a copy into the shared memory outside the owned ranges",
    "a copy from the shared memory outside the shared arena",
    "a scratch arena too small for describe",
    "a value whose size is not the size of the type",
    "a query past the last query",
    "a span past the spans of the query",
    "an observer past the last observer",
    "a trigger past the triggers of the observer",
    "a function before an init or a reload of BRIDGE_FUNC",
    "a scratch arena too small for the sort",
    "a sorted id outside the sorted ids",
    "a type that the terms of the system that runs do not reach",
    "the entry find is not set",
    "the entry queued is not set",
    "a scratch arena too small for find",
    "a scratch arena too small for queued",
    "the entry holders is not set",
    "the entry clone is not set",
    "a scratch arena too small for holders",
    "a scratch arena too small for clone",
    "a listed id past the list of the query",
    "the entry resize is not set",
    "an item past the room of the list",
    "a scratch arena too small for the items of a list",
    "a field that is no list of its type",
    "a list whose block lies outside the heap",
    "the entry send is not set",
    "a message past the messages of the observer",
    "a removed value of a trigger with none, or of a term past the terms",
    "no thread key is free for the table of the module"
};

void native_fail(const bridge_api_t *api, uint32_t check)
{
    backend_instance_t *i = native_get_instance(api);
    uint32_t none = 0;

    if (!check || check >= BRIDGE_NATIVE_CHECKS)
        check = BRIDGE_NATIVE_CHECKS;
    atomic_compare_exchange_strong(&i->failed, &none, check);
    if (i->calling == os_get_thread_id())
        NATIVE_JUMP(*i->jump);
    native_end_thread();
}

int native_tell_failed(backend_instance_t *i, uint32_t outer,
    backend_err_t *err)
{
    uint32_t check = atomic_exchange(&i->failed, outer);

    if (!check)
        return (0);
    snprintf(err->text, sizeof(err->text), "the module failed a check: %s",
        NATIVE_CHECK_NAMES[check % BRIDGE_NATIVE_CHECKS]);
    return (-1);
}
