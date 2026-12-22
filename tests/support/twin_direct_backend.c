/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "twin_direct.h"

int twin_direct_open(twin_direct_t *t, twin_use_t use, backend_err_t *err)
{
    backend_setting_t copies = { "copies", BACKEND_STRING, {},
        { .s = getenv("TEST_COPIES") } };
    const char *paths[] = { TWIN_CHECK_PATH, TWIN_CHECK_PATH, TWIN_ROWS_PATH,
        TWIN_ROWS_BLIND_PATH };
    backend_source_t source = { .path = paths[use] };

    t->lib = backend_open(use == TWIN_HEADERS_BLIND ? BRIDGE_NATIVE_BLIND_PATH
        : BRIDGE_NATIVE_PATH,
        &t->api, err);
    t->be = t->lib ? t->api.backend_create(&copies, 1, err) : nullptr;
    t->block = t->be ? calloc(1, TWIN_BLOCK) : nullptr;
    t->memory = t->block ? t->api.memory_adopt(t->be, t->block, TWIN_BLOCK,
        err) : nullptr;
    t->module = t->memory ? t->api.module_compile(t->be, &source, err)
        : nullptr;
    return (!t->module);
}

void twin_direct_close(twin_direct_t *t)
{
    if (t->module)
        t->api.module_destroy(t->module);
    if (t->memory)
        t->api.memory_release(t->memory);
    if (t->be)
        t->api.backend_destroy(t->be);
    free(t->block);
    if (t->lib)
        backend_close(t->lib);
}
