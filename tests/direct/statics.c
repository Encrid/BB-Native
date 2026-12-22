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
