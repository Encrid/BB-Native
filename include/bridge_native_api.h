/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_NATIVE_API_H
    #define BRIDGE_NATIVE_API_H

    #include <stddef.h>
    #include <string.h>

    #include "bridge_abi.h"
    #include "bridge_check.h"
    #include "bridge_schema.h"

    #ifdef _WIN32
        #define BRIDGE_NATIVE_EXPORT [[gnu::dllexport]]
    #else
        #define BRIDGE_NATIVE_EXPORT [[gnu::visibility("default")]]
    #endif

    #define BRIDGE_NATIVE(name) \
        BRIDGE_NATIVE_EXPORT int bridge_##name( \
            [[maybe_unused]] const bridge_api_t *api)

    #define BRIDGE_NATIVE_STATE(api, T, ...) \
        bridge_native_put(api, &(T){ __VA_ARGS__ }, sizeof(T))

typedef struct bridge_api bridge_api_t;

enum bridge_native_check : uint32_t {
    BRIDGE_NATIVE_CHECK_SLOT = BRIDGE_CHECK_SLOT,
    BRIDGE_NATIVE_CHECK_WRITE = BRIDGE_CHECK_WRITE,
    BRIDGE_NATIVE_CHECK_FIELD = BRIDGE_CHECK_FIELD,
    BRIDGE_NATIVE_CHECK_TABLE = BRIDGE_CHECK_TABLE,
    BRIDGE_NATIVE_CHECK_COLUMN = BRIDGE_CHECK_COLUMN,
    BRIDGE_NATIVE_CHECK_ROW = BRIDGE_CHECK_ROW,
    BRIDGE_NATIVE_CHECK_ID = BRIDGE_CHECK_ID,
    BRIDGE_NATIVE_CHECK_KEPT = BRIDGE_CHECK_KEPT,
    BRIDGE_NATIVE_CHECK_TOGGLE = BRIDGE_CHECK_TOGGLE,
    BRIDGE_NATIVE_CHECK_OWNED = BRIDGE_CHECK_OWNED,
    BRIDGE_NATIVE_CHECK_ARENA = BRIDGE_CHECK_ARENA,
    BRIDGE_NATIVE_CHECK_SCRATCH = BRIDGE_CHECK_SCRATCH,
    BRIDGE_NATIVE_CHECK_SIZE = BRIDGE_CHECK_SIZE,
    BRIDGE_NATIVE_CHECK_QUERY = BRIDGE_CHECK_QUERY,
    BRIDGE_NATIVE_CHECK_SPAN = BRIDGE_CHECK_SPAN,
    BRIDGE_NATIVE_CHECK_OBSERVER = BRIDGE_CHECK_OBSERVER,
    BRIDGE_NATIVE_CHECK_TRIGGER = BRIDGE_CHECK_TRIGGER,
    BRIDGE_NATIVE_CHECK_START = BRIDGE_CHECK_START,
    BRIDGE_NATIVE_CHECK_SORT = BRIDGE_CHECK_SORT,
    BRIDGE_NATIVE_CHECK_SORTED = BRIDGE_CHECK_SORTED,
    BRIDGE_NATIVE_CHECK_ACCESS = BRIDGE_CHECK_ACCESS,
    BRIDGE_NATIVE_CHECK_FIND = BRIDGE_CHECK_FIND,
    BRIDGE_NATIVE_CHECK_QUEUED = BRIDGE_CHECK_QUEUED,
    BRIDGE_NATIVE_CHECK_SCRATCH_FIND = BRIDGE_CHECK_SCRATCH_FIND,
    BRIDGE_NATIVE_CHECK_SCRATCH_QUEUED = BRIDGE_CHECK_SCRATCH_QUEUED,
    BRIDGE_NATIVE_CHECK_HOLDERS = BRIDGE_CHECK_HOLDERS,
    BRIDGE_NATIVE_CHECK_CLONE = BRIDGE_CHECK_CLONE,
    BRIDGE_NATIVE_CHECK_SCRATCH_HOLDERS = BRIDGE_CHECK_SCRATCH_HOLDERS,
    BRIDGE_NATIVE_CHECK_SCRATCH_CLONE = BRIDGE_CHECK_SCRATCH_CLONE,
    BRIDGE_NATIVE_CHECK_LISTED = BRIDGE_CHECK_LISTED,
    BRIDGE_NATIVE_CHECK_RESIZE = BRIDGE_CHECK_RESIZE,
    BRIDGE_NATIVE_CHECK_LIST = BRIDGE_CHECK_LIST,
    BRIDGE_NATIVE_CHECK_SCRATCH_LIST = BRIDGE_CHECK_SCRATCH_LIST,
    BRIDGE_NATIVE_CHECK_NO_LIST = BRIDGE_CHECK_NO_LIST,
    BRIDGE_NATIVE_CHECK_HEAP = BRIDGE_CHECK_HEAP,
    BRIDGE_NATIVE_CHECK_SEND = BRIDGE_CHECK_SEND,
    BRIDGE_NATIVE_CHECK_MESSAGE = BRIDGE_CHECK_MESSAGE,
    BRIDGE_NATIVE_CHECK_REMOVED = BRIDGE_CHECK_REMOVED,
    BRIDGE_NATIVE_CHECK_KEY = BRIDGE_CHECK_KEY,
    BRIDGE_NATIVE_CHECKS = BRIDGE_CHECKS
};

struct bridge_api {
    uint32_t (*declare)(const bridge_api_t *api, uint32_t at);
    uint32_t (*add_system)(const bridge_api_t *api, uint32_t at);
    uint32_t (*observe)(const bridge_api_t *api, uint32_t at);
    uint64_t (*spawn)(const bridge_api_t *api);
    void (*destroy)(const bridge_api_t *api, uint64_t id);
    void (*attach)(const bridge_api_t *api, uint64_t id, uint32_t slot,
        uint32_t ptr);
    void (*detach)(const bridge_api_t *api, uint64_t id, uint32_t slot);
    uint32_t (*alloc)(const bridge_api_t *api, uint32_t len);
    uint8_t *shared_base;
    uint8_t *private_base;
    uint32_t (*describe)(const bridge_api_t *api, uint32_t at);
    uint32_t (*find)(const bridge_api_t *api, uint32_t at);
    uint32_t (*queued)(const bridge_api_t *api, uint32_t out, uint32_t len);
    uint32_t (*holders)(const bridge_api_t *api, uint32_t at);
    uint32_t (*clone)(const bridge_api_t *api, uint32_t at);
    void (*resize)(const bridge_api_t *api, uint32_t at);
    void (*send)(const bridge_api_t *api, uint32_t slot, uint32_t ptr);
    void (*fail)(const bridge_api_t *api, uint32_t check);
    bool started;
};

typedef struct {
    const void *bytes;
    uint32_t len;
} bridge_native_bytes_t;

[[noreturn]] static inline void bridge_native_fail(const bridge_api_t *api,
    enum bridge_native_check check)
{
    api->fail(api, check);
    __builtin_unreachable();
}

static inline bridge_header_t *bridge_native_get_header(const bridge_api_t *api)
{
    return ((bridge_header_t *)api->private_base);
}

static inline uint32_t bridge_native_get_free(const bridge_header_t *h)
{
    return ((h->scratch_used + 7u) & ~7u);
}

static inline uint32_t bridge_native_lend(const bridge_api_t *api,
    const void *bytes, uint32_t len)
{
    const bridge_header_t *h = bridge_native_get_header(api);
    uint32_t used = bridge_native_get_free(h);

    if (used > h->scratch_len || len > h->scratch_len - used)
        return (0);
    if (len)
        memcpy(api->private_base + h->scratch + used, bytes, len);
    return (h->scratch + used);
}

static inline uint32_t bridge_native_put(const bridge_api_t *api,
    const void *bytes, uint32_t len)
{
    bridge_header_t *h = bridge_native_get_header(api);
    uint32_t at = bridge_native_lend(api, bytes, len);

    if (at)
        h->scratch_used = at - h->scratch + len;
    return (at);
}

#endif
