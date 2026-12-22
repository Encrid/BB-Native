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

#if defined(__APPLE__)
    #include <dlfcn.h>
    #include <pthread.h>

constexpr size_t UNLOAD_KEYS = 4096;

typedef int (*unload_init_t)(const void *api);

static int unload_count(const char *path)
{
    alignas(8) static uint8_t api[1024] = {};
    void *lib = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    void *found = lib ? dlsym(lib, "bridge_init") : nullptr;
    unload_init_t init = nullptr;
    int count = -1;

    if (found) {
        memcpy(&init, &found, sizeof(init));
        count = init(api);
    }
    if (lib)
        dlclose(lib);
    return (count);
}

int direct_unload(const char *mode)
{
    const char *path = strcmp(mode, "unload-pinned") ? NUNLOAD_PATH
        : NUNLOAD_PINNED_PATH;
    int first = unload_count(path);

    printf("%s: the first load counts %d, the second %d\n", mode, first,
        unload_count(path));
    return (first != 1);
}

static int32_t key_call(const backend_api_t *api, backend_t *be,
    backend_module_t *m, bool none, backend_err_t *err)
{
    static pthread_key_t keys[UNLOAD_KEYS];
    alignas(8) uint8_t own[sizeof(bridge_header_t)] = {};
    uint32_t size = sizeof(bridge_header_t);
    backend_memory_import_t memory = { "bridge", BRIDGE_PRIVATE,
        api->memory_adopt(be, own, sizeof(own), err) };
    backend_instance_t *i;
    backend_func_t *f;
    int32_t status = -1;
    size_t n = 0;

    memcpy(own + offsetof(bridge_header_t, size), &size, sizeof(size));
    i = memory.memory ? api->instance_create(m, &memory, 1, err) : nullptr;
    f = i ? api->instance_get_func(i, "init", err) : nullptr;
    while (f && none && n < UNLOAD_KEYS && !pthread_key_create(&keys[n], nullptr))
        n++;
    if (f && api->call(f, &status, err))
        status = -1;
    while (n > 0)
        (void)pthread_key_delete(keys[--n]);
    if (i)
        api->instance_destroy(i);
    if (memory.memory)
        api->memory_release(memory.memory);
    return (status);
}

int direct_key(const backend_api_t *api, backend_t *be, const char *mode)
{
    backend_err_t err = {};
    backend_source_t source = { .path = NUNLOAD_PATH };
    backend_module_t *m = api->module_compile(be, &source, &err);
    int32_t status = m ? key_call(api, be, m, !strcmp(mode, "key-none"),
        &err) : -1;

    if (status < 0)
        printf("%s: %s\n", mode, err.text);
    else
        printf("%s: init counts %d\n", mode, status);
    if (m)
        api->module_destroy(m);
    return (!m);
}
#else

int direct_unload(const char *mode)
{
    printf("%s: only on macOS\n", mode);
    return (0);
}

int direct_key([[maybe_unused]] const backend_api_t *api,
    [[maybe_unused]] backend_t *be, const char *mode)
{
    printf("%s: only on macOS\n", mode);
    return (0);
}
#endif
