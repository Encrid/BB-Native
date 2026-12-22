/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#define instance_create native_create_checked
#include "native_instance.c"
#undef instance_create

static uint8_t *blind_private(const backend_memory_import_t *memories,
    uint32_t count)
{
    uint32_t k = 0;

    while (k < count && strcmp(memories[k].field, BRIDGE_PRIVATE))
        k++;
    return (k < count ? (uint8_t *)memories[k].memory : nullptr);
}

/*
** The build bridge_native_blind takes this file in place of
** src/native_instance.c. It drops the check of the size of the header: it
** shows the check a known size, and puts the size back after.
*/
BACKEND_EXPORT backend_instance_t *instance_create(backend_module_t *m,
    const backend_memory_import_t *memories, uint32_t count,
    backend_err_t *err)
{
    uint8_t *own = blind_private(memories, count);
    uint32_t known = sizeof(bridge_header_t);
    uint32_t size = 0;
    backend_instance_t *i;

    if (own)
        memcpy(&size, own + offsetof(bridge_header_t, size), sizeof(size));
    if (own)
        memcpy(own + offsetof(bridge_header_t, size), &known, sizeof(known));
    i = native_create_checked(m, memories, count, err);
    if (own)
        memcpy(own + offsetof(bridge_header_t, size), &size, sizeof(size));
    return (i);
}
