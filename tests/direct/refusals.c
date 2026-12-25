/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The refusal rule: each input that triggers a refusal of the backend gives
** the text of that refusal, and the state stays as it was. The seeds 1 to
** REFUSE_SEEDS each make REFUSE_PUTS inputs. A failed input writes its seed,
** its index, the text that the backend gives and the text of the table.
** The first input of each text writes it, so the check of the messages of
** src finds it.
**
** The table is the list of the refusals of src: the settings of
** backend_create, the path of module_compile, the block of memory_adopt, the
** imported memories of instance_create, the entries of define_func, and the
** exports of instance_get_func. A refused create makes no folder. After the
** inputs of a seed, the backend still makes an instance of a module. The
** rule fails also when the seeds reach no input of a text of the table, or
** of an accepted create, instance or entry.
**
** The false, rules-refusals-unchecked, runs the backend
** bridge_native_unchecked, which adopts a null block. It must fail.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "bridge_abi.h"
#include "direct.h"

constexpr uint32_t REFUSE_SEEDS = 64;
constexpr uint32_t REFUSE_PUTS = 32;
constexpr uint32_t REFUSE_WORD = 240;
constexpr uint32_t REFUSE_KINDS = 6;

typedef struct {
    uint64_t state;
    uint32_t seed;
    uint32_t put;
} refuse_gen_t;

typedef struct {
    const backend_api_t *api;
    backend_t *be;
    backend_module_t *m;
    const char *copies;
} refuse_run_t;

/* The texts of the refusals of src, with the place of their word. */
static const char *const REFUSE_TABLE[] = {
    "it knows no setting '%.100s'",
    "it states the setting %s 2 times",
    "the setting %s is a folder, as a text",
    "it needs the setting copies: a folder for the copies of the modules",
    "this backend opens a module's library by its path, and was handed none",
    "cannot open the library '%.180s'",
    "an adopted block has no address: its pointer is null",
    "cannot give a module the memory it imports: the memory '%s' is null",
    "cannot give a module the memory it imports: the memory '%s' is of "
        "'%s', not of 'bridge'",
    "cannot give a module the memory it imports: the memory '%s' comes 2 "
        "times",
    "the native SDK has no entry '%.100s'",
    "no exported function 'bridge_%.150s'"
};

constexpr uint32_t REFUSE_TEXTS = sizeof(REFUSE_TABLE) / sizeof(*REFUSE_TABLE);
constexpr uint32_t REFUSE_CREATED = REFUSE_TEXTS;
constexpr uint32_t REFUSE_MADE = REFUSE_TEXTS + 1;
constexpr uint32_t REFUSE_KEPT = REFUSE_TEXTS + 2;
constexpr uint32_t REFUSE_REACH = REFUSE_TEXTS + 3;

/*
** The count of the inputs of each text of the table, and of the 3 accepted
** paths: a create, an instance and an entry. The rule fails when one is 0.
*/
static uint32_t refuse_reached[REFUSE_REACH];
/* The text of the last count, and the texts that the rule has written. */
static uint32_t refuse_text;
static bool refuse_said[REFUSE_REACH];

static const char *const REFUSE_ENTRIES[] = {
    "declare", "add_system", "observe", "spawn", "destroy", "attach", "detach",
    "alloc", "describe", "find", "queued", "holders", "clone", "resize", "send"
};

static const char *const REFUSE_FIELDS[] = { "shared", "private", "other" };

static void refuse_count(uint32_t text)
{
    refuse_reached[text]++;
    refuse_text = text;
}

/* Gives the next number of splitmix64. */
static uint64_t refuse_next(refuse_gen_t *g)
{
    uint64_t z = (g->state += 0x9e3779b97f4a7c15ull);

    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
    return (z ^ (z >> 31));
}

static uint32_t refuse_below(refuse_gen_t *g, uint32_t n)
{
    return ((uint32_t)(refuse_next(g) % n));
}

/* Writes a word of 1 to most letters. It starts with Q: no name of src does. */
static void refuse_word(refuse_gen_t *g, char *word, uint32_t most)
{
    uint32_t len = 1 + refuse_below(g, most);

    for (uint32_t k = 0; k < len; k++)
        word[k] = (char)('a' + refuse_below(g, 26));
    word[0] = 'Q';
    word[len] = '\0';
}

static bool refuse_same(refuse_gen_t *g, const char *what, const char *got,
    const char *want)
{
    if (!strcmp(got, want)) {
        if (!refuse_said[refuse_text])
            printf("refused: %s\n", got);
        refuse_said[refuse_text] = true;
        return (true);
    }
    printf("seed %u, input %u: %s: the backend gives '%s', the table gives "
        "'%s'\n", g->seed, g->put, what, got, want);
    return (false);
}

static bool refuse_exists(const char *path)
{
    struct stat s;

    return (!stat(path, &s));
}

/* A list of settings of backend_create: the first fault in it refuses. */
static bool refuse_create(const refuse_run_t *r, refuse_gen_t *g)
{
    char key[REFUSE_WORD + 1];
    char folder[512];
    char want[256] = "";
    backend_setting_t s[3] = {};
    backend_err_t err = {};
    uint32_t count = refuse_below(g, 4);
    const char *found = nullptr;
    backend_t *be;
    bool made;

    refuse_word(g, key, 120);
    snprintf(folder, sizeof(folder), "%s/r%u-%u", r->copies, g->seed, g->put);
    for (uint32_t k = 0; k < count; k++) {
        uint32_t pick = refuse_below(g, 8);

        s[k] = (backend_setting_t){ pick ? "copies" : key, BACKEND_STRING, {},
            { .s = folder } };
        if (pick == 1)
            s[k].v.s = nullptr;
        if (pick == 2)
            s[k].v.s = "";
        if (pick == 3)
            s[k].kind = BACKEND_INT;
        if (pick == 4)
            s[k].key = nullptr;
    }
    for (uint32_t k = 0; k < count && !*want; k++) {
        const char *name = s[k].key ? s[k].key : "";

        uint32_t text = strcmp(name, "copies") ? 0 : found ? 1
            : s[k].kind != BACKEND_STRING || !s[k].v.s || !*s[k].v.s ? 2
            : REFUSE_REACH;

        if (text < REFUSE_REACH) {
            snprintf(want, sizeof(want), REFUSE_TABLE[text], name);
            refuse_count(text);
        }
        found = s[k].v.s;
    }
    if (!*want && !found) {
        snprintf(want, sizeof(want), "%s", REFUSE_TABLE[3]);
        refuse_count(3);
    }
    refuse_reached[REFUSE_CREATED] += !*want;
    be = r->api->backend_create(s, count, &err);
    made = refuse_exists(folder);
    if (be)
        r->api->backend_destroy(be);
    if (!*want && be && made)
        return (true);
    if (*want && !be && made)
        printf("seed %u, input %u: a refused create made its folder\n",
            g->seed, g->put);
    return (*want && !be && !made
        && refuse_same(g, "backend_create", err.text, want));
}

/* A path of module_compile: none, empty, or a library that is not there. */
static bool refuse_compile(const refuse_run_t *r, refuse_gen_t *g)
{
    char path[REFUSE_WORD + 1];
    char want[256];
    backend_err_t err = {};
    uint32_t pick = refuse_below(g, 4);
    backend_source_t source = { .path = pick == 0 ? nullptr
        : pick == 1 ? "" : path };
    backend_module_t *m;

    refuse_word(g, path, REFUSE_WORD);
    if (pick < 2)
        snprintf(want, sizeof(want), "%s", REFUSE_TABLE[4]);
    else
        snprintf(want, sizeof(want), REFUSE_TABLE[5], path);
    refuse_count(pick < 2 ? 4 : 5);
    m = r->api->module_compile(r->be, &source, &err);
    if (m)
        r->api->module_destroy(m);
    return (!m && refuse_same(g, "module_compile", err.text, want));
}

static bool refuse_adopt(const refuse_run_t *r, refuse_gen_t *g)
{
    backend_err_t err = {};
    backend_memory_t *p = r->api->memory_adopt(r->be, nullptr,
        refuse_below(g, 4096), &err);

    refuse_count(6);
    if (p) {
        r->api->memory_release(p);
        printf("seed %u, input %u: memory_adopt: the backend adopts a null "
            "block, the table gives '%s'\n", g->seed, g->put, REFUSE_TABLE[6]);
        return (false);
    }
    return (refuse_same(g, "memory_adopt", err.text, REFUSE_TABLE[6]));
}

/*
** Gives the text of the first refused memory of the imports, or "" if none.
** The first private memory is checked first, as it holds the header. Each
** header is whole, so only the memories refuse.
*/
static void refuse_model_imports(const backend_memory_import_t *in,
    uint32_t count, char *want, size_t size)
{
    uint32_t text = REFUSE_REACH;

    bool shared = false;
    bool own = false;
    bool *taken;
    uint32_t k = 0;

    while (k < count && strcmp(in[k].field, "private"))
        k++;
    if (k < count && !in[k].memory) {
        snprintf(want, size, REFUSE_TABLE[7], in[k].field);
        refuse_count(7);
        return;
    }
    for (k = 0; k < count; k++) {
        taken = !strcmp(in[k].field, "shared") ? &shared
            : !strcmp(in[k].field, "private") ? &own : nullptr;
        if (!taken)
            continue;
        text = !in[k].memory ? 7 : strcmp(in[k].ns, "bridge") ? 8
            : *taken ? 9 : REFUSE_REACH;
        if (text < REFUSE_REACH) {
            snprintf(want, size, REFUSE_TABLE[text], in[k].field, in[k].ns);
            refuse_count(text);
            return;
        }
        *taken = true;
    }
    refuse_count(REFUSE_MADE);
}

/*
** The imports of instance_create: 1 to 4 memories, and the first private one
** is whole, so the header passes.
*/
static bool refuse_imports(const refuse_run_t *r, refuse_gen_t *g)
{
    alignas(8) static uint8_t own[256];
    uint32_t size = sizeof(bridge_header_t);
    backend_err_t err = {};
    backend_memory_import_t in[4];
    uint32_t count = 1 + refuse_below(g, 4);
    uint32_t first = refuse_below(g, count);
    char want[256] = "";
    backend_memory_t *p;
    backend_instance_t *i;
    bool held;

    memcpy(own + offsetof(bridge_header_t, size), &size, sizeof(size));
    p = r->api->memory_adopt(r->be, own, sizeof(own), &err);
    for (uint32_t k = 0; k < count; k++) {
        in[k].ns = refuse_below(g, 5) ? "bridge" : "other";
        in[k].field = REFUSE_FIELDS[refuse_below(g, 3)];
        in[k].memory = refuse_below(g, 6) ? p : nullptr;
    }
    in[first].field = "private";
    in[first].memory = p;
    refuse_model_imports(in, count, want, sizeof(want));
    i = r->api->instance_create(r->m, in, count, &err);
    held = *want ? !i && refuse_same(g, "instance_create", err.text, want)
        : i != nullptr;
    if (!held && !*want)
        printf("seed %u, input %u: instance_create: the backend refuses "
            "'%s', the table gives an instance\n", g->seed, g->put, err.text);
    if (i)
        r->api->instance_destroy(i);
    r->api->memory_release(p);
    return (held);
}

/* Makes an instance of the module with a whole header, or gives null. */
static backend_instance_t *refuse_instance(const refuse_run_t *r,
    backend_memory_t **p)
{
    alignas(8) static uint8_t own[256];
    uint32_t size = sizeof(bridge_header_t);
    backend_err_t err = {};
    backend_memory_import_t in = { "bridge", "private", nullptr };
    backend_instance_t *i;

    memcpy(own + offsetof(bridge_header_t, size), &size, sizeof(size));
    *p = r->api->memory_adopt(r->be, own, sizeof(own), &err);
    in.memory = *p;
    i = *p ? r->api->instance_create(r->m, &in, 1, &err) : nullptr;
    if (!i && *p)
        r->api->memory_release(*p);
    return (i);
}

/* An entry of define_func: a name of the SDK or a new word, in a namespace. */
static bool refuse_entry(const refuse_run_t *r, refuse_gen_t *g)
{
    char word[REFUSE_WORD + 1];
    char want[256] = "";
    backend_err_t err = {};
    backend_memory_t *p = nullptr;
    backend_instance_t *i = refuse_instance(r, &p);
    uint32_t pick = refuse_below(g, 2 * sizeof(REFUSE_ENTRIES)
        / sizeof(*REFUSE_ENTRIES));
    bool known = pick < sizeof(REFUSE_ENTRIES) / sizeof(*REFUSE_ENTRIES);
    backend_entry_t entry = { refuse_below(g, 3) ? "bridge" : "other",
        known ? REFUSE_ENTRIES[pick] : word, nullptr, nullptr, nullptr };
    int got;
    bool held;

    if (!i)
        return (printf("seed %u, input %u: no instance\n", g->seed, g->put),
            false);
    refuse_word(g, word, REFUSE_WORD);
    if (!known || strcmp(entry.ns, "bridge"))
        snprintf(want, sizeof(want), REFUSE_TABLE[10], entry.field);
    refuse_count(*want ? 10 : REFUSE_KEPT);
    got = r->api->define_func(i, &entry, &err);
    held = *want ? got && refuse_same(g, "define_func", err.text, want) : !got;
    if (!held && !*want)
        printf("seed %u, input %u: define_func: the backend refuses '%s' of "
            "'%s'\n", g->seed, g->put, entry.field, entry.ns);
    r->api->instance_destroy(i);
    r->api->memory_release(p);
    return (held);
}

/* A function of instance_get_func that the module does not export. */
static bool refuse_export(const refuse_run_t *r, refuse_gen_t *g)
{
    char word[REFUSE_WORD + 1];
    char want[256];
    backend_err_t err = {};
    backend_memory_t *p = nullptr;
    backend_instance_t *i = refuse_instance(r, &p);
    backend_func_t *f;

    if (!i)
        return (printf("seed %u, input %u: no instance\n", g->seed, g->put),
            false);
    refuse_word(g, word, REFUSE_WORD);
    snprintf(want, sizeof(want), REFUSE_TABLE[11], word);
    refuse_count(11);
    f = r->api->instance_get_func(i, word, &err);
    r->api->instance_destroy(i);
    r->api->memory_release(p);
    return (!f && refuse_same(g, "instance_get_func", err.text, want));
}

static bool (*const REFUSE_MAKERS[REFUSE_KINDS])(const refuse_run_t *,
    refuse_gen_t *) = {
    refuse_create, refuse_compile, refuse_adopt, refuse_imports, refuse_entry,
    refuse_export
};

/* After the refusals of a seed, the backend still makes an instance. */
static bool refuse_still_works(const refuse_run_t *r, uint32_t seed)
{
    backend_memory_t *p = nullptr;
    backend_instance_t *i = refuse_instance(r, &p);

    if (!i)
        return (printf("seed %u: after the refusals, the backend makes no "
            "instance\n", seed), false);
    r->api->instance_destroy(i);
    r->api->memory_release(p);
    return (true);
}

int direct_refusals(const backend_api_t *api, backend_t *be)
{
    backend_err_t err = {};
    backend_source_t source = { .path = NSLICE_ROWS_PATH };
    refuse_run_t r = { api, be, api->module_compile(be, &source, &err),
        getenv("TEST_COPIES") };
    uint32_t held = 0;
    bool all;

    if (!r.m || !r.copies)
        return (printf("FAIL: %s\n", err.text), 1);
    memset(refuse_reached, 0, sizeof(refuse_reached));
    for (uint32_t seed = 1; seed <= REFUSE_SEEDS; seed++) {
        refuse_gen_t g = { seed, seed, 0 };

        all = true;
        for (; g.put < REFUSE_PUTS; g.put++) {
            uint32_t kind = refuse_below(&g, REFUSE_KINDS);

            all &= REFUSE_MAKERS[kind](&r, &g);
        }
        held += all && refuse_still_works(&r, seed);
    }
    api->module_destroy(r.m);
    for (uint32_t k = 0; k < REFUSE_REACH; k++)
        if (!refuse_reached[k]) {
            printf("the refusal rule reached no input of %s %u\n",
                k < REFUSE_TEXTS ? "the text" : "the accepted path",
                k < REFUSE_TEXTS ? k : k - REFUSE_TEXTS);
            held = 0;
        }
    printf("the refusal rule: %u seeds hold of %u\n", held, REFUSE_SEEDS);
    return (held != REFUSE_SEEDS);
}
