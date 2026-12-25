/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The beside rule: for each seed, a folder with seeded libraries, other files
** and a module, each library of a seeded format with seeded imports: of other
** libraries of the folder, of names that are no file there, of other files,
** of itself and of the module. The rule: the folder of the copy holds the
** module and exactly the libraries that the module needs, through the imports
** of each library it needs, and no other file. A module of no known format
** gets each library, and so does a module that needs a library of no known
** format, whose imports cannot be followed. The first row word names the
** build: whole, or a cut. The cut every gives each library, and shallow follows
** no import of a library. The cut cased takes only a name that ends with the
** plain suffix, in its case. The cut forward reads no forward of a PE file,
** bare adds no suffix to a name, and link keeps a link with no target.
** Each seed runs for the whole build, and a cut stops at its first failed seed.
** A failed seed prints "seed <n>: ".
*/
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
    #include <process.h>
#else
    #include <unistd.h>
#endif

#include "beside.h"
#include "rows.h"

#ifdef _WIN32
    #define BESIDE_PROCESS _getpid()
#else
    #define BESIDE_PROCESS getpid()
#endif

static const char *const BESIDE_REACH_NAMES[BESIDE_REACH_KINDS] = {
    "a module in the PE format", "a module in the ELF format",
    "a module in the Mach-O format", "a library needed only through another",
    "a library imported again", "an import of a name that is no file",
    "an import of a file that is no library",
    "a needed library of no known format", "a module of no known format",
    "a library that the module does not need",
    "a PE file with delayed imports", "a Mach-O name under @rpath",
    "a library whose suffix is not the plain one",
    "a needed library named by a forward of a PE file",
    "a needed library named with no suffix",
    "a needed library that is a relative link"
};

static uint64_t beside_seeds[BESIDE_SEEDS];
static uint32_t beside_seed_count;
static uint32_t beside_reach[BESIDE_REACH_KINDS];
static char beside_base[400];

static uint64_t next(uint64_t *rng)
{
    uint64_t z = (*rng += 0x9E37'79B9'7F4A'7C15ull);

    z = (z ^ (z >> 30)) * 0xBF58'476D'1CE4'E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D0'49BB'1331'11EBull;
    return (z ^ (z >> 31));
}

/*
** The file name of library k. In a part of the seeds, Windows and macOS get a
** suffix with capitals, and Linux gets a versioned name.
*/
static void library_name(uint32_t k, uint64_t seed, char *name, size_t size)
{
    uint64_t rng = seed + k;
    uint64_t other = next(&rng) % 4 ? 0 : next(&rng) | 2u;

    beside_reach[BESIDE_REACH_SUFFIX] += other != 0;
#if defined(_WIN32) || defined(__APPLE__)
    snprintf(name, size, "s%u" BESIDE_LIBRARY, k);
    for (char *c = strchr(name, '.'); *c; c++, other >>= 1)
        *c = (char)(other & 1 ? toupper((unsigned char)*c) : *c);
#else
    snprintf(name, size, other ? "s%u" BESIDE_LIBRARY ".1"
        : "s%u" BESIDE_LIBRARY, k);
#endif
}

/*
** An import code: below BESIDE_MOST a library of the folder, BESIDE_MOST the
** module, 1000 and up a name that is no file, 2000 and up another file.
*/
static void import_name(uint32_t code, uint64_t seed, char *name, size_t size)
{
    char *c;

    if (code == BESIDE_MOST)
        snprintf(name, size, "module.mod");
    else if (code >= 2'000)
        snprintf(name, size, "n%u.txt", code - 2'000);
    else if (code >= 1'000)
        snprintf(name, size, "gone%u" BESIDE_LIBRARY, code - 1'000);
    else
        library_name(code, seed, name, size);
#if defined(_WIN32) || defined(__APPLE__)
    for (c = name; code < BESIDE_MOST && (seed >> (code % 61)) & 1 && *c; c++)
        *c = (char)toupper((unsigned char)*c);
#else
    (void)c;
    (void)seed;
#endif
}

static uint32_t pick_import(beside_world_t *w, uint32_t self, uint64_t *rng)
{
    uint64_t kind = next(rng) % 20;

    if (kind < 14 && w->libraries)
        return ((uint32_t)(next(rng) % w->libraries));
    if (kind < 16)
        return (1'000 + (uint32_t)(next(rng) % 4));
    if (kind < 18 && w->others)
        return (2'000 + (uint32_t)(next(rng) % w->others));
    return (kind < 19 ? BESIDE_MOST : self);
}

static void make_world(beside_world_t *w, uint64_t seed)
{
    uint64_t rng = seed;
    uint32_t k = 0;
    uint32_t j;

    memset(w, 0, sizeof(*w));
    w->seed = seed;
    w->libraries = (uint32_t)(next(&rng) % (BESIDE_MOST + 1));
    w->others = (uint32_t)(next(&rng) % 8);
    for (; k <= BESIDE_MOST; k++) {
        if (k < w->libraries || k == BESIDE_MOST) {
            w->formats[k] = (enum beside_format)(next(&rng) % 3);
            w->formats[k] = next(&rng) % 16 ? w->formats[k] : BESIDE_JUNK;
            w->counts[k] = (uint32_t)(next(&rng) % (BESIDE_IMPORTS + 1));
            for (j = 0; j < w->counts[k]; j++)
                w->imports[k][j] = pick_import(w, k, &rng);
        }
    }
    w->format = seed % 16 == 5 ? BESIDE_JUNK : (enum beside_format)(seed % 3);
    w->formats[BESIDE_MOST] = w->format;
}

/* Tells if library k is a link: only on Linux and macOS, in some seeds. */
static bool is_link(uint32_t k, uint64_t seed)
{
#ifdef _WIN32
    (void)k;
    (void)seed;
    return (false);
#else
    uint64_t rng = seed * 131 + k;

    return (next(&rng) % 4 == 0);
#endif
}

/*
** Counts how a file that the code reads names the needed library code, and if
** that library is a link.
*/
static void count_way(const beside_world_t *w, uint32_t from, uint32_t j)
{
    char name[BESIDE_NAME];
    int way;

    import_name(w->imports[from][j], w->seed, name, sizeof(name));
    way = w->formats[from] == BESIDE_PE ? beside_way(name, w->seed, j) : 0;
    beside_reach[BESIDE_REACH_FORWARD] += way == 1;
    beside_reach[BESIDE_REACH_BARE] += way == 2;
    beside_reach[BESIDE_REACH_LINK] += is_link(w->imports[from][j], w->seed);
}

static bool direct(const beside_world_t *w, uint32_t code)
{
    uint32_t j = 0;

    while (j < w->counts[BESIDE_MOST] && w->imports[BESIDE_MOST][j] != code)
        j++;
    return (j < w->counts[BESIDE_MOST]);
}

/*
** Marks each library that the file from needs. A delayed PE import and a
** Mach-O name under @rpath count only when they name a library that the copy
** needs, from a file that the code reads.
*/
static void mark_needed(beside_world_t *w, uint32_t from, uint32_t depth)
{
    uint32_t count = w->counts[from];
    uint32_t delayed = (uint32_t)(w->seed % (count + 1));
    uint32_t j = 0;
    uint32_t code;

    for (; j < count; j++) {
        code = w->imports[from][j];
        beside_reach[BESIDE_REACH_MISSING] += code >= 1'000 && code < 2'000;
        beside_reach[BESIDE_REACH_NOT_LIBRARY] += code >= 2'000;
        if (code >= w->libraries)
            continue;
        count_way(w, from, j);
        beside_reach[BESIDE_REACH_DELAY] += w->formats[from] == BESIDE_PE
            && j >= count - delayed;
        beside_reach[BESIDE_REACH_RPATH] += w->formats[from] == BESIDE_MACHO
            && (w->seed >> j) & 1;
        beside_reach[BESIDE_REACH_CYCLE] += w->needed[code];
        if (w->needed[code])
            continue;
        w->needed[code] = true;
        beside_reach[BESIDE_REACH_DEEP] += depth > 0 && !direct(w, code);
        beside_reach[BESIDE_REACH_JUNK_SIBLING] += w->formats[code]
            == BESIDE_JUNK;
        w->all = w->all || w->formats[code] == BESIDE_JUNK;
        if (w->formats[code] != BESIDE_JUNK)
            mark_needed(w, code, depth + 1);
    }
}

/*
** Writes library k of the folder. On Linux and macOS, a part of the libraries
** are links to a file beside them that is no library, as a versioned library
** is a link to the file of its version.
*/
static int write_library(const beside_world_t *w, const char *folder,
    const char *path, uint32_t k, char names[][BESIDE_NAME], uint64_t seed)
{
    char target[32];
    char whole[600];

    if (k < w->libraries && is_link(k, seed)) {
        snprintf(target, sizeof(target), "v%u.bin", k);
        snprintf(whole, sizeof(whole), "%s/%s", folder, target);
        return (os_link_make(path, target) || beside_write(whole,
            w->formats[k], names, w->counts[k], seed));
    }
    return (beside_write(path, w->formats[k], names, w->counts[k], seed));
}

static int write_file(const beside_world_t *w, const char *folder,
    uint32_t k, uint64_t seed)
{
    char names[BESIDE_IMPORTS][BESIDE_NAME];
    char path[600];
    char name[BESIDE_NAME];
    uint32_t j = 0;

    for (; j < w->counts[k]; j++)
        import_name(w->imports[k][j], seed, names[j], BESIDE_NAME);
    if (k == BESIDE_MOST)
        snprintf(name, sizeof(name), "module.mod");
    else if (k < w->libraries)
        library_name(k, seed, name, sizeof(name));
    else
        snprintf(name, sizeof(name), "n%u.txt", k - w->libraries);
    snprintf(path, sizeof(path), "%s/%s", folder, name);
    if (k >= w->libraries && k != BESIDE_MOST)
        return (beside_write(path, BESIDE_JUNK, names, 0, seed));
    return (write_library(w, folder, path, k, names, seed));
}

static int write_world(const beside_world_t *w, const char *from,
    const char *copy, uint64_t seed)
{
    uint32_t k = 0;
    char sub[600];
    int failed = 0;

    snprintf(sub, sizeof(sub), "%s/sub" BESIDE_LIBRARY, from);
    failed = os_folder_make(from) || os_folder_make(copy)
        || os_folder_make(sub) || write_file(w, from, BESIDE_MOST, seed)
        || write_file(w, copy, BESIDE_MOST, seed);

    for (; !failed && k < w->libraries + w->others; k++)
        failed = write_file(w, from, k, seed);
    return (failed);
}

const char *beside_check(const beside_world_t *w, const char *copy, char *bad,
    size_t size)
{
    bool held[BESIDE_MOST] = {};
    bool is_folder = false;
    os_folder_t *f = os_folder_open(copy);
    const char *name = f ? os_folder_read_entry(f, &is_folder) : nullptr;
    const char *fault = f ? nullptr : "the folder of the copy does not list";
    unsigned k = BESIDE_MOST;
    char tail[16];
    char path[700];
    os_file_info_t info;
    bool every = w->format == BESIDE_JUNK || w->all;

    for (; !fault && name; name = os_folder_read_entry(f, &is_folder)) {
        if (!strcmp(name, "module.mod"))
            continue;
        snprintf(bad, size, "%s", name);
        snprintf(path, sizeof(path), "%s/%s", copy, name);
        if (os_get_file_info(path, &info))
            fault = "the copy holds a library that does not open";
        else if (sscanf(name, "%*[sS]%u%15s", &k, tail) != 2 || k >= w->libraries)
            fault = "the copy holds a file that is no library of the folder";
        else if (!every && !w->needed[k])
            fault = "the copy holds a library that the module does not need";
        else
            held[k] = true;
    }
    for (k = 0; !fault && k < w->libraries; k++)
        if ((w->needed[k] || every) && !held[k]) {
            snprintf(bad, size, "s%u" BESIDE_LIBRARY, k);
            fault = "the copy lacks a library that the module needs";
        }
    if (f)
        os_folder_close(f);
    return (fault);
}

static int run_seed(uint64_t seed, beside_give_t give)
{
    static beside_world_t w;
    char from[512];
    char copy[512];
    char root[480];
    char bad[BESIDE_NAME] = "";
    const char *fault = "the folder of the seed cannot be written";
    uint32_t k = 0;

    make_world(&w, seed);
    snprintf(root, sizeof(root), "%s/%llu", beside_base,
        (unsigned long long)seed);
    snprintf(from, sizeof(from), "%s/from", root);
    snprintf(copy, sizeof(copy), "%s/copy", root);
    (void)os_path_remove(root);
    if (!os_folder_make(root) && !write_world(&w, from, copy, seed)) {
        if (w.format != BESIDE_JUNK)
            mark_needed(&w, BESIDE_MOST, 0);
        give(from, "module.mod", copy);
        fault = beside_check(&w, copy, bad, sizeof(bad));
    }
    beside_reach[w.format == BESIDE_JUNK ? BESIDE_REACH_JUNK_MODULE
        : (enum beside_reach)w.format] += 1;
    for (; w.format != BESIDE_JUNK && !w.all && k < w.libraries; k++)
        beside_reach[BESIDE_REACH_LEFT] += !w.needed[k];
    (void)os_path_remove(root);
    if (fault)
        printf("seed %llu: %s: %s\n", (unsigned long long)seed, fault, bad);
    return (fault != nullptr);
}

/*
** Writes a folder of 170 libraries and a module that imports 2 of them, as a
** folder of game binaries is, and a copy folder with the module.
*/
static int write_many(const char *from, const char *copy)
{
    char names[2][BESIDE_NAME];
    char path[600];
    int failed = os_folder_make(from) || os_folder_make(copy);

    for (uint32_t k = 0; !failed && k < 170; k++) {
        snprintf(path, sizeof(path), "%s/s%u" BESIDE_LIBRARY, from, k);
        failed = beside_write(path, BESIDE_PE, names, 0, 0);
    }
    snprintf(names[0], BESIDE_NAME, "s0" BESIDE_LIBRARY);
    snprintf(names[1], BESIDE_NAME, "s1" BESIDE_LIBRARY);
    snprintf(path, sizeof(path), "%s/module.mod", from);
    failed = failed || beside_write(path, BESIDE_PE, names, 2, 0);
    snprintf(path, sizeof(path), "%s/module.mod", copy);
    return (failed || beside_write(path, BESIDE_PE, names, 2, 0));
}

/*
** Times the libraries that a module gets among the 170 beside it. It prints
** the time of 1 load, and claims nothing.
*/
static void time_many(beside_give_t give)
{
    char from[512];
    char copy[512];
    uint64_t start;
    uint64_t spent;

    snprintf(from, sizeof(from), "%s/many/from", beside_base);
    snprintf(copy, sizeof(copy), "%s/many/copy", beside_base);
    (void)os_path_remove(from);
    if (write_many(from, copy))
        return;
    start = os_get_now();
    give(from, "module.mod", copy);
    spent = os_get_now() - start;
    printf("the libraries beside a module among 170 took %.2f ms a load\n",
        (double)spent / 1e6);
}

static int run(int argc, char **argv)
{
    const char *word = argc > 1 ? argv[1] : "";
    beside_give_t give = !strcmp(word, "every") ? beside_cut_give_beside
        : !strcmp(word, "shallow") ? beside_shallow_give_beside
        : !strcmp(word, "cased") ? beside_cased_give_beside
        : !strcmp(word, "forward") ? beside_forward_give_beside
        : !strcmp(word, "bare") ? beside_bare_give_beside
        : !strcmp(word, "link") ? beside_link_give_beside
        : !strcmp(word, "whole") ? native_give_beside : nullptr;
    bool whole = !strcmp(word, "whole");
    uint32_t held = 0;
    uint32_t k = 0;
    int damaged = 0;

    if (!give)
        return (printf("FAIL: name the build: whole, every, shallow, "
            "cased, forward, bare or link\n"), 1);
    memset(beside_reach, 0, sizeof(beside_reach));
#ifdef _WIN32
    beside_reach[BESIDE_REACH_LINK] = 1;
#else
    beside_reach[BESIDE_REACH_FORWARD] = 1;
    beside_reach[BESIDE_REACH_BARE] = 1;
#endif
    (void)os_folder_make(BESIDE_DIR);
    snprintf(beside_base, sizeof(beside_base), "%s/%d", BESIDE_DIR,
        (int)BESIDE_PROCESS);
    (void)os_folder_make(beside_base);
    for (; k < beside_seed_count && (whole || held == k); k++)
        held += !run_seed(beside_seeds[k], give);
    for (k = 0; k < BESIDE_REACH_KINDS && (!whole || beside_reach[k]); k++)
        ;
    if (k < BESIDE_REACH_KINDS)
        printf("the beside rule reached no input: %s\n", BESIDE_REACH_NAMES[k]);
    else if (whole)
        printf("the beside rule reached each kind of input of this system\n");
    if (whole || held == beside_seed_count)
        damaged = beside_damaged(give, beside_base);
    if (whole)
        time_many(give);
    (void)os_path_remove(beside_base);
    printf("the beside rule %s for the %s build: %u seeds hold of %u\n",
        held == beside_seed_count && !damaged ? "held" : "failed", argv[1],
        held, beside_seed_count);
    return (held != beside_seed_count || damaged);
}

static bool read_seeds(const char *path)
{
    FILE *f = fopen(path, "r");
    char word[32];
    char *end = nullptr;
    bool good = f != nullptr;

    while (good && fscanf(f, "%31s", word) == 1) {
        good = beside_seed_count < BESIDE_SEEDS && *word >= '0'
            && *word <= '9';
        if (good)
            beside_seeds[beside_seed_count++] = strtoull(word, &end, 10);
        good = good && !*end;
    }
    if (f)
        (void)fclose(f);
    return (good && beside_seed_count > 0);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc < 2 || !read_seeds(argv[1]))
        return (printf("FAIL: give the file of the seeds, then a build or "
            "none\n"), 1);
    return (argc > 2 ? run(argc - 1, argv + 1) : rows_run(run));
}
