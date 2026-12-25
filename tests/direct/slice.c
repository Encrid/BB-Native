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

typedef struct {
    const char *what;
    uint32_t size;
    bridge_slice_t slice;
} slice_put_t;

static const slice_put_t SLICE_PUTS[] = {
    { "a header of 152 bytes with slice 2 of 2", BRIDGE_HEADER_SPLIT, { 2, 2 } },
    { "a header of 152 bytes with slice 0 of 0", BRIDGE_HEADER_SPLIT, { 0, 0 } },
    { "a header of 148 bytes", sizeof(bridge_header_t), { 0, 0 } }
};

static int32_t slice_call(const backend_api_t *api, backend_instance_t *i,
    const char *name)
{
    backend_err_t err = {};
    backend_func_t *f = api->instance_get_func(i, name, &err);
    int32_t status = -1;

    if (!f || api->call(f, &status, &err))
        return (-1);
    return (status);
}

static int32_t slice_walk(const backend_api_t *api, backend_t *be,
    backend_module_t *m, const slice_put_t *put)
{
    backend_err_t err = {};
    alignas(8) uint8_t own[BRIDGE_HEADER_SPLIT] = {};
    backend_memory_import_t memory = { "bridge", BRIDGE_PRIVATE,
        api->memory_adopt(be, own, sizeof(own), &err) };
    backend_instance_t *i;
    int32_t rows = -1;

    memcpy(own + offsetof(bridge_header_t, size), &put->size,
        sizeof(put->size));
    memcpy(own + BRIDGE_SLICE_AT, &put->slice, sizeof(put->slice));
    i = memory.memory ? api->instance_create(m, &memory, 1, &err) : nullptr;
    if (i && !slice_call(api, i, "init"))
        rows = slice_call(api, i, "rows");
    if (i)
        api->instance_destroy(i);
    if (memory.memory)
        api->memory_release(memory.memory);
    return (rows);
}

int direct_slice(const backend_api_t *api, backend_t *be, const char *mode)
{
    backend_err_t err = {};
    backend_source_t source = { .path = !strcmp(mode, "slice-old")
        ? NSLICE_ROWS_OLD_PATH : !strcmp(mode, "slice-blind")
        ? NSLICE_ROWS_BLIND_PATH : NSLICE_ROWS_PATH };
    backend_module_t *m = api->module_compile(be, &source, &err);

    if (!m)
        return (printf("FAIL: %s\n", err.text), 1);
    for (size_t k = 0; k < sizeof(SLICE_PUTS) / sizeof(*SLICE_PUTS); k++)
        printf("%s: walks %d of 10 rows\n", SLICE_PUTS[k].what,
            slice_walk(api, be, m, &SLICE_PUTS[k]));
    api->module_destroy(m);
    return (0);
}
