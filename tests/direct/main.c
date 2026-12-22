/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bridge_abi.h"
#include "bridge_backend.h"
#include "direct.h"
#include "rows.h"

static int calls;
static int refuse_at;
static const backend_api_t *nest_api;
static backend_func_t *nest_func;

/*
** Counts the calls, and refuses the call refuse_at. With nest_func, the first
** call runs init again on the same instance, as a nested call: its first
** spawn is the call 2, which refuses.
*/
static int spawn_stub([[maybe_unused]] void *ud,
    [[maybe_unused]] const uint64_t *args, uint64_t *result)
{
    backend_err_t err = {};
    int32_t status = 0;
    int mine = ++calls;

    *result = 5;
    if (nest_func && mine == 1)
        (void)nest_api->call(nest_func, &status, &err);
    return (mine == refuse_at ? -1 : 0);
}

static backend_t *lent_be;
static backend_memory_t *lent_memory;

static backend_instance_t *lent_create(const backend_api_t *api,
    backend_module_t *m, backend_err_t *err)
{
    alignas(8) static uint8_t own[sizeof(bridge_header_t)];
    uint32_t size = sizeof(bridge_header_t);
    backend_memory_import_t memory = { "bridge", BRIDGE_PRIVATE, nullptr };

    memcpy(own + offsetof(bridge_header_t, size), &size, sizeof(size));
    if (!lent_memory)
        lent_memory = api->memory_adopt(lent_be, own, sizeof(own), err);
    memory.memory = lent_memory;
    return (lent_memory ? api->instance_create(m, &memory, 1, err)
        : nullptr);
}

static void lent_release(const backend_api_t *api, backend_t *be)
{
    if (lent_memory)
        api->memory_release(lent_memory);
    lent_memory = nullptr;
    api->backend_destroy(be);
}

static backend_instance_t *made(const backend_api_t *api, backend_module_t *m,
    bool spawns)
{
    backend_err_t err = {};
    backend_entry_t spawn = { "bridge", "spawn", spawn_stub, nullptr,
        nullptr };
    backend_instance_t *i = lent_create(api, m, &err);

    if (i && spawns)
        (void)api->define_func(i, &spawn, &err);
    return (i);
}

static int32_t called(const backend_api_t *api, backend_instance_t *i,
    const char *name)
{
    backend_err_t err = {};
    backend_func_t *f = i ? api->instance_get_func(i, name, &err) : nullptr;
    int32_t status = -2;

    if (f)
        (void)api->call(f, &status, &err);
    return (status);
}

static int enter(const backend_api_t *api, backend_t *be, const char *mode)
{
    backend_err_t err = {};
    backend_source_t source = { .path = NCOVER_PATH };
    backend_module_t *m = api->module_compile(be, &source, &err);
    backend_instance_t *one = nullptr;
    backend_instance_t *two = nullptr;

    calls = 0;
    refuse_at = !strncmp(mode, "enter-refused", 13) ? 1
        : !strncmp(mode, "enter-nested", 12) ? 2 : 0;
    one = m ? made(api, m, strcmp(mode, "enter-unset")) : nullptr;
    nest_api = api;
    nest_func = one && refuse_at == 2 ? api->instance_get_func(one, "init",
        &err) : nullptr;
    printf("%.*s: init %d, calls %d\n", (int)strcspn(mode + 6, "-") + 6,
        mode, called(api, one, "init"), calls);
    if (m && !strcmp(mode, "enter-late")) {
        two = made(api, m, true);
        printf("late %d, calls %d\n", called(api, two, "late"), calls);
    }
    if (two)
        api->instance_destroy(two);
    if (one)
        api->instance_destroy(one);
    if (m)
        api->module_destroy(m);
    return (!m);
}

/*
** Makes an instance with the header size of the mode. header-none gives no
** memory, header-twice gives the private memory 2 times, and header-ns gives
** it in another namespace. header-null gives a null shared memory before it,
** and header-bare gives a null private memory.
** A mode such as header-200-ns or header-ns-twice joins 2 faults. Each mode
** with no size has a header of 148 bytes. A mode such as
** header-152-in-151 gives a private memory of 151 bytes, else of 152.
*/
static int header(const backend_api_t *api, backend_t *be, const char *mode)
{
    backend_err_t err = {};
    backend_source_t source = { .path = NCOVER_PATH };
    backend_module_t *m = api->module_compile(be, &source, &err);
    alignas(8) uint8_t own[BRIDGE_HEADER_SPLIT] = {};
    uint32_t size = (uint32_t)atoi(mode + 7);
    const char *in = strstr(mode, "-in-");
    backend_memory_t *held = api->memory_adopt(be, own,
        in ? (uint64_t)atoi(in + 4) : sizeof(own), &err);
    bool null = strstr(mode, "-null") != nullptr;
    bool bare = strstr(mode, "-bare") != nullptr;
    backend_memory_import_t memory[2] = {
        { strstr(mode, "-ns") ? "other" : "bridge",
            null ? BRIDGE_SHARED : BRIDGE_PRIVATE, null || bare ? nullptr
            : held },
        { "bridge", BRIDGE_PRIVATE, held } };
    uint32_t count = !strcmp(mode, "header-none") ? 0
        : strstr(mode, "twice") || null ? 2 : 1;
    backend_instance_t *i;

    if (!size)
        size = sizeof(bridge_header_t);
    memcpy(own + offsetof(bridge_header_t, size), &size, sizeof(size));
    i = m && held ? api->instance_create(m, memory, count, &err) : nullptr;
    printf("%s: %s\n", mode, i ? "made" : err.text);
    if (i)
        api->instance_destroy(i);
    if (held)
        api->memory_release(held);
    if (m)
        api->module_destroy(m);
    return (!m);
}

static int find_stub([[maybe_unused]] void *ud,
    [[maybe_unused]] const uint64_t *args, uint64_t *result)
{
    *result = 7;
    return (0);
}

static const char *const SEEK_ENTRIES[6][2] = {
    { "queued", "queue" },
    { "holders", "hold" },
    { "clone", "copy" },
    { "resize", "grow" },
    { "send", "post" },
    { "find", "seek" }
};

static int seek(const backend_api_t *api, backend_t *be, const char *mode)
{
    backend_err_t err = {};
    backend_source_t source = { .path = NCOVER_PATH };
    backend_module_t *m = api->module_compile(be, &source, &err);
    uint32_t k = 0;
    backend_instance_t *i = m ? lent_create(api, m, &err) : nullptr;
    backend_func_t *f = nullptr;
    int32_t status = -2;

    while (k < 5 && !strstr(mode, SEEK_ENTRIES[k][0]))
        k++;
    if (i && strstr(mode, "-set"))
        (void)api->define_func(i, &(backend_entry_t){ "bridge",
            SEEK_ENTRIES[k][0], find_stub, nullptr, nullptr }, &err);
    if (i)
        f = api->instance_get_func(i, SEEK_ENTRIES[k][1], &err);
    if (f && api->call(f, &status, &err))
        printf("%s: %s\n", mode, err.text);
    else
        printf("%s: found %d\n", mode, status);
    if (i)
        api->instance_destroy(i);
    if (m)
        api->module_destroy(m);
    return (!m);
}

/*
** Adopts a block with a null pointer. The backend refuses it with a message.
** The mode adopt-null-unchecked runs bridge_native_unchecked, which takes it.
*/
static int adopt_null(const backend_api_t *api, backend_t *be,
    const char *mode)
{
    backend_err_t err = {};
    backend_memory_t *held = api->memory_adopt(be, nullptr,
        BRIDGE_HEADER_SPLIT, &err);

    printf("%s: %s\n", mode, held ? "adopted" : err.text);
    if (held)
        api->memory_release(held);
    return (0);
}

static int pick(const backend_api_t *api, backend_t *be, const char *mode)
{
    if (!strncmp(mode, "enter-", 6))
        return (enter(api, be, mode));
    if (!strncmp(mode, "find-", 5))
        return (seek(api, be, mode));
    if (!strncmp(mode, "slice-", 6))
        return (direct_slice(api, be, mode));
    if (!strncmp(mode, "unload-", 7))
        return (direct_unload(mode));
    if (!strncmp(mode, "key-", 4))
        return (direct_key(api, be, mode));
    if (!strncmp(mode, "copies-", 7))
        return (direct_copies(mode));
    if (!strncmp(mode, "statics-", 8))
        return (direct_statics(api, be, mode));
    if (!strncmp(mode, "started-", 8))
        return (direct_started(api, be, mode));
    if (!strncmp(mode, "rules-", 6))
        return (direct_rules(api, be, mode));
    if (!strncmp(mode, "adopt-", 6))
        return (adopt_null(api, be, mode));
    return (header(api, be, mode));
}

static const char *const PICKED[] = {
    "enter-", "header-", "find-", "slice-", "unload-", "key-", "copies-",
    "statics-", "started-", "rules-", "adopt-"
};

static bool picked(int argc, char **argv)
{
    for (size_t k = 0; argc > 1 && k < sizeof(PICKED) / sizeof(*PICKED); k++)
        if (!strncmp(argv[1], PICKED[k], strlen(PICKED[k])))
            return (true);
    return (false);
}

static int refuse_entry(const backend_api_t *api, backend_module_t *m,
    const char *name)
{
    backend_err_t err = {};
    backend_entry_t entry = { "bridge", name, nullptr, nullptr, nullptr };
    backend_instance_t *i = lent_create(api, m, &err);
    int refused = api->define_func(i, &entry, &err);

    api->instance_destroy(i);
    if (!refused)
        return (printf("FAIL: an entry the SDK has not was kept\n"), 1);
    printf("an entry the SDK has not is refused: %s\n", err.text);
    return (0);
}

static void poke_edges(const backend_api_t *api, backend_t *be,
    backend_module_t *m)
{
    backend_err_t err = {};
    backend_setting_t keyless = {};
    backend_entry_t wrong = { "other", "spawn", nullptr, nullptr, nullptr };
    backend_source_t empty = { .path = "" };
    backend_source_t missing = { .path = "no-such-library" };
    backend_import_t out[2] = {};
    backend_instance_t *i = lent_create(api, m, &err);

    (void)api->backend_create(&keyless, 1, &err);
    (void)api->module_compile(be, &empty, &err);
    (void)api->module_compile(be, &missing, &err);
    (void)api->module_list_imports(m, out, 1);
    if (api->define_func(i, &wrong, &err))
        printf("another namespace is refused: %s\n", err.text);
    api->instance_set_work_limit(i, 1);
    api->instance_set_timeout(i, 1);
    api->instance_set_memory_limit(i, 1);
    api->instance_set_element_limit(i, 1);
    api->instance_destroy(i);
}

static void poke_missing(const backend_api_t *api, backend_t *be)
{
    backend_err_t err = {};
    backend_source_t source = { .path = NCOVER_PATH };
    backend_module_t *m = api->module_compile(be, &source, &err);
    backend_instance_t *i = lent_create(api, m, &err);
    backend_func_t *init = api->instance_get_func(i, "init", &err);
    int32_t status = 0;

    (void)api->call(init, &status, &err);
    api->instance_destroy(i);
    api->module_destroy(m);
}

static void poke_all(const backend_api_t *api, backend_t *be,
    backend_module_t *m)
{
    poke_edges(api, be, m);
    poke_missing(api, be);
}

static int run(int argc, char **argv)
{
    backend_api_t api;
    backend_err_t err = {};
    backend_source_t source = { .path = NMOVER_PATH };
    backend_setting_t copies = { "copies", BACKEND_STRING, {},
        { .s = getenv("TEST_COPIES") } };
    backend_t *be;
    backend_module_t *m;
    void *lib = backend_open(argc > 1 && !strcmp(argv[1], "rules-header-longer")
        ? BRIDGE_NATIVE_LONGER_PATH : argc > 1 && strstr(argv[1], "-unchecked")
        ? BRIDGE_NATIVE_UNCHECKED_PATH : argc > 1 && strstr(argv[1], "-runon")
        ? BRIDGE_NATIVE_RUNON_PATH : argc > 1 && strstr(argv[1], "-leaks")
        ? BRIDGE_NATIVE_LEAKS_PATH : BRIDGE_NATIVE_PATH, &api, &err);
    int failed;

    if (!lib)
        return (printf("FAIL: %s\n", err.text), 1);
    be = api.backend_create(&copies, 1, &err);
    if (!be)
        return (printf("FAIL: %s\n", err.text), backend_close(lib), 1);
    if (picked(argc, argv)) {
        lent_be = be;
        failed = pick(&api, be, argv[1]);
        lent_release(&api, be);
        backend_close(lib);
        return (failed);
    }
    lent_be = be;
    m = api.module_compile(be, &source, &err);
    failed = !m || refuse_entry(&api, m, argc > 1 ? argv[1] : "");
    if (failed)
        printf("FAIL: %s\n", err.text);
    else
        poke_all(&api, be, m);
    if (m)
        api.module_destroy(m);
    lent_release(&api, be);
    backend_close(lib);
    return (failed);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    return (argc > 1 ? run(argc, argv) : rows_run(run));
}
