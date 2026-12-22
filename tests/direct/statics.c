/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "bridge_abi.h"
#include "direct.h"

/*
** Makes an instance of the image, and calls its init. The init of nunload
** adds 1 to a static of the image, and gives it.
*/
static int32_t statics_init(const backend_api_t *api, backend_t *be,
    backend_module_t *m)
{
    backend_err_t err = {};
    alignas(8) uint8_t own[sizeof(bridge_header_t)] = {};
    uint32_t size = sizeof(bridge_header_t);
    backend_memory_import_t memory = { "bridge", BRIDGE_PRIVATE,
        api->memory_adopt(be, own, sizeof(own), &err) };
    backend_instance_t *i;
    backend_func_t *f;
    int32_t status = -1;

    memcpy(own + offsetof(bridge_header_t, size), &size, sizeof(size));
    i = m && memory.memory ? api->instance_create(m, &memory, 1, &err)
        : nullptr;
    f = i ? api->instance_get_func(i, "init", &err) : nullptr;
    if (f && api->call(f, &status, &err))
        status = -1;
    if (i)
        api->instance_destroy(i);
    if (memory.memory)
        api->memory_release(memory.memory);
    return (status);
}

static int32_t started_call(const backend_api_t *api, backend_instance_t *i,
    const char *name, backend_err_t *err)
{
    backend_func_t *f = i ? api->instance_get_func(i, name, err) : nullptr;
    int32_t status = -1;

    if (!f || api->call(f, &status, err))
        return (-1);
    return (status);
}

/*
** Two instances of one image of nslice_rows. The first runs init. With
** started-second, the second runs rows with no init of its own. With
** started-own, it runs its init first.
*/
int direct_started(const backend_api_t *api, backend_t *be, const char *mode)
{
    backend_err_t err = {};
    backend_source_t source = { .path = NSLICE_ROWS_PATH };
    backend_module_t *m = api->module_compile(be, &source, &err);
    alignas(8) uint8_t own[2][sizeof(bridge_header_t)] = {};
    uint32_t size = sizeof(bridge_header_t);
    backend_memory_import_t memory[2] = {};
    backend_instance_t *i[2] = {};
    int32_t rows = -1;

    for (int k = 0; k < 2; k++) {
        memcpy(own[k] + offsetof(bridge_header_t, size), &size, sizeof(size));
        memory[k] = (backend_memory_import_t){ "bridge", BRIDGE_PRIVATE,
            api->memory_adopt(be, own[k], sizeof(own[k]), &err) };
        i[k] = m && memory[k].memory
            ? api->instance_create(m, &memory[k], 1, &err) : nullptr;
    }
    if (i[1] && !started_call(api, i[0], "init", &err)
        && (strcmp(mode, "started-own") || !started_call(api, i[1], "init",
            &err)))
        rows = started_call(api, i[1], "rows", &err);
    if (rows < 0)
        printf("%s: %s\n", mode, err.text);
    else
        printf("%s: the second instance walks %d rows\n", mode, rows);
    for (int k = 0; k < 2; k++) {
        if (i[k])
            api->instance_destroy(i[k]);
        if (memory[k].memory)
            api->memory_release(memory[k].memory);
    }
    if (m)
        api->module_destroy(m);
    return (!m);
}

/*
** Two instances of one module, as two worlds in one process make. With
** statics-two-images, each comes from its own module_compile, as each load
** of Bridge does. With statics-one-image, both come from one image.
*/
int direct_statics(const backend_api_t *api, backend_t *be, const char *mode)
{
    backend_err_t err = {};
    backend_source_t source = { .path = NUNLOAD_PATH };
    backend_module_t *one = api->module_compile(be, &source, &err);
    backend_module_t *two = strcmp(mode, "statics-one-image")
        ? api->module_compile(be, &source, &err) : one;
    int32_t first = statics_init(api, be, one);

    printf("%s: the first instance counts %d, the second %d\n", mode, first,
        statics_init(api, be, two));
    if (two && two != one)
        api->module_destroy(two);
    if (one)
        api->module_destroy(one);
    return (!one || !two);
}
