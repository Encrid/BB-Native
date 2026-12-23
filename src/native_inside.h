/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_BACKENDS_NATIVE_INSIDE_H
    #define BRIDGE_BACKENDS_NATIVE_INSIDE_H

    #include <setjmp.h>
    #include <stdatomic.h>
    #include <stddef.h>
    #include <stdio.h>

    #include "bridge_backend.h"
    #include "bridge_native.h"
    #include "os.h"

    #if (defined(NATIVE_CUT_LENGTH) || defined(NATIVE_CUT_ADOPT) \
        || defined(NATIVE_CUT_CASE) || defined(NATIVE_CUT_RUN_ON) \
        || defined(NATIVE_CUT_NESTED) || defined(NATIVE_CUT_HEADER_SIZE) \
        || defined(NATIVE_CUT_EVERY) || defined(NATIVE_CUT_SHALLOW)) \
        && !defined(BRIDGE_NATIVE_TEST_BUILD)
        #error NATIVE_CUT_* is for the test build of BB-Native only
    #endif
    #ifdef NATIVE_CUT_LENGTH
constexpr bool NATIVE_LONGER = true;
    #else
constexpr bool NATIVE_LONGER = false;
    #endif
    #ifdef NATIVE_CUT_ADOPT
constexpr bool NATIVE_ANY_BLOCK = true;
    #else
constexpr bool NATIVE_ANY_BLOCK = false;
    #endif
    #ifdef NATIVE_CUT_CASE
constexpr bool NATIVE_CASED = true;
    #else
constexpr bool NATIVE_CASED = false;
    #endif
    #ifdef NATIVE_CUT_RUN_ON
constexpr bool NATIVE_RUN_ON = true;
    #else
constexpr bool NATIVE_RUN_ON = false;
    #endif
    #ifdef NATIVE_CUT_NESTED
constexpr bool NATIVE_NESTED_LEAKS = true;
    #else
constexpr bool NATIVE_NESTED_LEAKS = false;
    #endif
    #ifdef NATIVE_CUT_HEADER_SIZE
constexpr bool NATIVE_ANY_HEADER = true;
    #else
constexpr bool NATIVE_ANY_HEADER = false;
    #endif
    #ifdef NATIVE_CUT_EVERY
constexpr bool NATIVE_EVERY = true;
    #else
constexpr bool NATIVE_EVERY = false;
    #endif
    #ifdef NATIVE_CUT_SHALLOW
constexpr bool NATIVE_SHALLOW = true;
    #else
constexpr bool NATIVE_SHALLOW = false;
    #endif

    #ifdef _WIN32
        #define WIN32_LEAN_AND_MEAN
        #include <windows.h>
        #define NATIVE_SET_JUMP(at) setjmp(at)
        #define NATIVE_JUMP(at) longjmp(at, 1)
    #else
        #include <pthread.h>
        #define NATIVE_SET_JUMP(at) _setjmp(at)
        #define NATIVE_JUMP(at) _longjmp(at, 1)
    #endif

enum native_entry : uint32_t {
    NATIVE_DECLARE,
    NATIVE_ADD_SYSTEM,
    NATIVE_OBSERVE,
    NATIVE_SPAWN,
    NATIVE_DESTROY,
    NATIVE_ATTACH,
    NATIVE_DETACH,
    NATIVE_ALLOC,
    NATIVE_DESCRIBE,
    NATIVE_FIND,
    NATIVE_QUEUED,
    NATIVE_HOLDERS,
    NATIVE_CLONE,
    NATIVE_RESIZE,
    NATIVE_SEND,
    NATIVE_ENTRIES
};

struct backend {
    char *copies;
};

struct backend_module {
    void *lib;
    char *copy;
};

struct backend_func {
    backend_instance_t *instance;
    int (*fn)(const bridge_api_t *);
    backend_func_t *next;
};

struct backend_memory {
    uint8_t *ptr;
    uint64_t len;
};

struct backend_instance {
    backend_module_t *m;
    bridge_api_t api;
    backend_fn_t fns[NATIVE_ENTRIES];
    void *uds[NATIVE_ENTRIES];
    uint64_t calling;
    int refused;
    backend_func_t *funcs;
    jmp_buf *jump;
    _Atomic uint32_t failed;
};

static inline backend_instance_t *native_get_instance(const bridge_api_t *api)
{
    char *base = (char *)api - offsetof(backend_instance_t, api);

    return ((backend_instance_t *)base);
}

static inline uint64_t native_enter(const bridge_api_t *api,
    enum native_entry entry, const uint64_t *args)
{
    backend_instance_t *i = native_get_instance(api);
    uint64_t result = 0;

    if (i->refused || !i->fns[entry])
        return (0);
    if (i->calling != os_get_thread_id())
        return (0);
    if (!i->fns[entry](i->uds[entry], args, &result))
        return (result);
    i->refused = 1;
    if (NATIVE_RUN_ON)
        return (0);
    NATIVE_JUMP(*i->jump);
}

[[nodiscard]] void *native_allocate(size_t size, const char *what,
    backend_err_t *err);

void native_fill_api(bridge_api_t *api);

constexpr char NATIVE_GIVE[] = "cannot give a module the memory it imports";

bool native_knows_header(const backend_memory_import_t *given,
    backend_err_t *err);
bool native_take_memory(backend_instance_t *i,
    const backend_memory_import_t *given, backend_err_t *err);

[[noreturn]] static inline void native_end_thread(void)
{
    #ifdef _WIN32
    ExitThread(1);
    #else
    pthread_exit(nullptr);
    #endif
}

[[noreturn]] void native_fail(const bridge_api_t *api, uint32_t check);

[[nodiscard]] int native_tell_failed(backend_instance_t *i, uint32_t outer,
    backend_err_t *err);

[[nodiscard]] int native_copies_take(backend_t *b,
    const backend_setting_t *settings, uint32_t count, backend_err_t *err);

[[nodiscard]] void *native_copy_open(const backend_t *b,
    const backend_source_t *source, char **copy, backend_err_t *err);

void native_copy_remove(char *copy);
void native_drop_key(void *lib);

[[nodiscard]] size_t native_name_at(const char *path);

[[nodiscard]] char *native_folder_of(const char *path, backend_err_t *err);

[[nodiscard]] char *native_join(const char *folder, const char *name,
    backend_err_t *err);

[[nodiscard]] int native_copy_file(const char *path, const char *copy);

constexpr uint32_t NATIVE_IMPORTS = 256;
constexpr size_t NATIVE_IMPORT_NAME = 256;

typedef struct {
    FILE *f;
    char (*names)[NATIVE_IMPORT_NAME];
    uint32_t count;
    bool full;
} native_imports_t;

typedef struct {
    uint64_t sections;
    uint32_t count;
} native_pe_map_t;

typedef struct {
    uint64_t at;
    uint16_t size;
    uint16_t count;
} native_elf_heads_t;

typedef struct {
    char wanted[NATIVE_IMPORTS][NATIVE_IMPORT_NAME];
    char files[NATIVE_IMPORTS][NATIVE_IMPORT_NAME];
    char read[NATIVE_IMPORTS][NATIVE_IMPORT_NAME];
    bool done[NATIVE_IMPORTS];
    uint32_t wanted_count;
    bool full;
    native_imports_t im;
} native_given_t;

void native_give_beside(const char *from, const char *skip,
    const char *folder);
void native_read_one(native_given_t *g, const char *folder, const char *name);
uint32_t native_wanted_at(const native_given_t *g, const char *name);
void native_give_all(const char *from, const char *skip, const char *folder);
bool native_give_one(const char *from, const char *folder, const char *name);
bool native_is_library(const char *name);

int native_read_imports(const char *path, native_imports_t *im);
size_t native_read_some(FILE *f, uint64_t at, void *to, size_t len);
bool native_read_at(FILE *f, uint64_t at, void *to, size_t len);
void native_add_import(native_imports_t *im, uint64_t at);
int native_imports_pe(native_imports_t *im);
int native_imports_elf(native_imports_t *im);
int native_imports_macho(native_imports_t *im);

uint64_t native_spawn(const bridge_api_t *api);
void native_destroy(const bridge_api_t *api, uint64_t id);
void native_attach(const bridge_api_t *api, uint64_t id, uint32_t slot,
    uint32_t ptr);
void native_detach(const bridge_api_t *api, uint64_t id, uint32_t slot);
uint32_t native_alloc(const bridge_api_t *api, uint32_t len);

uint32_t native_describe(const bridge_api_t *api, uint32_t at);
uint32_t native_find(const bridge_api_t *api, uint32_t at);
uint32_t native_queued(const bridge_api_t *api, uint32_t out, uint32_t len);
uint32_t native_holders(const bridge_api_t *api, uint32_t at);
uint32_t native_clone(const bridge_api_t *api, uint32_t at);
void native_resize(const bridge_api_t *api, uint32_t at);
void native_send(const bridge_api_t *api, uint32_t slot, uint32_t ptr);

#endif
