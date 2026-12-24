/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The damaged modules of the beside rule. A folder holds 4 libraries, a file
** that is no library and a folder. Its module imports the first 2 libraries,
** and each input damages the module: a cut at each 8th length, at 4 and at its
** last byte, 1 field of its format, or more names than the reader keeps. The
** rule: a module that the readers cannot follow gets each library, and a
** module whose rarer form is whole gets exactly what it needs. A module whose
** path cannot be opened, and a chain that names more than NATIVE_IMPORTS
** libraries, also get each library. A folder that is not there gets nothing, and
** gives nothing. A failed input prints "damage <n>: ".
*/
#include <stdio.h>
#include <string.h>

#include "beside.h"
#include "os.h"

enum beside_expect { BESIDE_ALL, BESIDE_NEEDS, BESIDE_NONE, BESIDE_FIRST };

typedef struct {
    enum beside_format format;
    enum beside_damage damage;
    enum beside_expect expect;
} beside_damaged_t;

/*
** A forward names a file that ends with .dll, so on Linux and macOS it names
** no library of the folder, and the module needs only the first one.
*/
#ifdef _WIN32
constexpr enum beside_expect BESIDE_SUFFIXED = BESIDE_NEEDS;
#else
constexpr enum beside_expect BESIDE_SUFFIXED = BESIDE_FIRST;
#endif

static const beside_damaged_t BESIDE_CASES[] = {
    { BESIDE_PE, BESIDE_WHOLE, BESIDE_NEEDS },
    { BESIDE_PE, BESIDE_LONG, BESIDE_ALL },
    { BESIDE_PE, BESIDE_NO_SIGN, BESIDE_ALL },
    { BESIDE_PE, BESIDE_PE32, BESIDE_ALL },
    { BESIDE_PE, BESIDE_OLD_DELAY, BESIDE_ALL },
    { BESIDE_PE, BESIDE_FAR_TABLE, BESIDE_ALL },
    { BESIDE_PE, BESIDE_FAR_NAME, BESIDE_ALL },
    { BESIDE_PE, BESIDE_NO_DIRS, BESIDE_NONE },
    { BESIDE_PE, BESIDE_FEW_DIRS, BESIDE_FIRST },
    { BESIDE_PE, BESIDE_NO_VSIZE, BESIDE_NEEDS },
    { BESIDE_PE, BESIDE_BIG_VSIZE, BESIDE_NEEDS },
    { BESIDE_PE, BESIDE_FAR_EXPORT, BESIDE_ALL },
    { BESIDE_PE, BESIDE_DOTTED, BESIDE_ALL },
    { BESIDE_PE, BESIDE_HIGH_BYTE, BESIDE_ALL },
    { BESIDE_PE, BESIDE_FLOOD, BESIDE_ALL },
    { BESIDE_PE, BESIDE_SECTIONS, BESIDE_ALL },
    { BESIDE_PE, BESIDE_NO_FUNCTIONS, BESIDE_NEEDS },
    { BESIDE_PE, BESIDE_FAR_FUNCTIONS, BESIDE_ALL },
    { BESIDE_PE, BESIDE_FAR_FORWARD, BESIDE_ALL },
    { BESIDE_PE, BESIDE_LONG_FORWARD, BESIDE_ALL },
    { BESIDE_PE, BESIDE_PATH_FORWARD, BESIDE_ALL },
    { BESIDE_PE, BESIDE_HIGH_FORWARD, BESIDE_ALL },
    { BESIDE_PE, BESIDE_PART_FORWARD, BESIDE_SUFFIXED },
    { BESIDE_PE, BESIDE_LONG_BARE, BESIDE_ALL },
    { BESIDE_PE, BESIDE_END_TABLE, BESIDE_ALL },
    { BESIDE_ELF, BESIDE_WHOLE, BESIDE_NEEDS },
    { BESIDE_ELF, BESIDE_LONG, BESIDE_ALL },
    { BESIDE_ELF, BESIDE_ELF32, BESIDE_ALL },
    { BESIDE_ELF, BESIDE_BIG, BESIDE_ALL },
    { BESIDE_ELF, BESIDE_SMALL_HEAD, BESIDE_ALL },
    { BESIDE_ELF, BESIDE_STATIC, BESIDE_NONE },
    { BESIDE_ELF, BESIDE_NO_NULL, BESIDE_ALL },
    { BESIDE_ELF, BESIDE_NO_STRTAB, BESIDE_ALL },
    { BESIDE_ELF, BESIDE_LOW_STRTAB, BESIDE_ALL },
    { BESIDE_ELF, BESIDE_HIGH_STRTAB, BESIDE_ALL },
    { BESIDE_ELF, BESIDE_FAR_SEGMENT, BESIDE_ALL },
    { BESIDE_MACHO, BESIDE_WHOLE, BESIDE_NEEDS },
    { BESIDE_MACHO, BESIDE_LONG, BESIDE_ALL },
    { BESIDE_MACHO, BESIDE_SMALL_CMD, BESIDE_ALL },
    { BESIDE_MACHO, BESIDE_LOW_NAME, BESIDE_ALL },
    { BESIDE_MACHO, BESIDE_HIGH_NAME, BESIDE_ALL },
    { BESIDE_MACHO, BESIDE_DIR_NAME, BESIDE_ALL }
};

static char beside_imports[2][BESIDE_NAME] = { "s0" BESIDE_LIBRARY,
    "s1" BESIDE_LIBRARY };

/*
** Writes the folder of the source: 4 libraries with no imports, a file that
** is no library, and a folder. The first library is wide if wide is set.
*/
static int write_from(const char *from, bool wide)
{
    beside_file_t file = { .format = BESIDE_PE, .names = beside_imports,
        .seed = 2, .damage = wide ? BESIDE_WIDE : BESIDE_WHOLE };
    char path[600];
    int failed = os_folder_make(from);

    for (uint32_t k = 0; !failed && k < 4; k++) {
        snprintf(path, sizeof(path), "%s/s%u" BESIDE_LIBRARY, from, k);
        failed = beside_put(path, &file);
        file.damage = BESIDE_WHOLE;
    }
    snprintf(path, sizeof(path), "%s/n0.txt", from);
    failed = failed || beside_write(path, BESIDE_JUNK, beside_imports, 0, 0);
    snprintf(path, sizeof(path), "%s/n", from);
    failed = failed || beside_write(path, BESIDE_JUNK, beside_imports, 0, 0);
    snprintf(path, sizeof(path), "%s/sub" BESIDE_LIBRARY, from);
    return (failed || os_folder_make(path));
}

/*
** Gives a copy of a module with the file of the input, or of no file when the
** name skip is no module, and checks the copy against the expected libraries.
*/
static const char *run_input(beside_give_t give, const char *root,
    const beside_file_t *file, const char *skip, enum beside_expect expect)
{
    static char bad[BESIDE_NAME];
    beside_world_t w = { .libraries = 4, .others = 1, .format = BESIDE_PE,
        .all = expect == BESIDE_ALL };
    char from[512];
    char copy[512];
    char path[2'048];

    w.needed[0] = expect == BESIDE_NEEDS || expect == BESIDE_FIRST;
    w.needed[1] = expect == BESIDE_NEEDS;
    snprintf(from, sizeof(from), "%s/from", root);
    snprintf(copy, sizeof(copy), "%s/copy", root);
    snprintf(path, sizeof(path), "%s/%s", copy, skip);
    (void)os_path_remove(copy);
    if (os_folder_make(copy) || (file && beside_put(path, file)))
        return ("the folder of the copy cannot be written");
    give(from, skip, copy);
    return (beside_check(&w, copy, bad, sizeof(bad)));
}

static int cut_all(beside_give_t give, const char *root,
    enum beside_format format)
{
    beside_file_t file = { .format = format, .names = beside_imports,
        .count = 2, .seed = 1 };
    const char *fault = run_input(give, root, &file, "module.mod",
        BESIDE_NEEDS);
    size_t end = beside_end;

    file.damage = BESIDE_CUT;
    for (size_t at = 0; !fault && at < end + 8; at += at < 8 ? 4 : 8) {
        file.cut = at < end ? at : end - 1;
        fault = run_input(give, root, &file, "module.mod", BESIDE_ALL);
    }
    if (fault)
        printf("damage cut of format %d at %zu: %s\n", (int)format,
            file.cut, fault);
    return (fault != nullptr);
}

static int wide_and_long(beside_give_t give, const char *root)
{
    beside_file_t file = { .format = BESIDE_PE, .names = beside_imports,
        .count = 2, .seed = 1, .damage = BESIDE_WIDE };
    char from[512];
    char skip[1'101];
    const char *fault = nullptr;
    int failed = 0;

    snprintf(from, sizeof(from), "%s/from", root);
    (void)os_path_remove(from);
    fault = write_from(from, true) ? "the folder cannot be written"
        : run_input(give, root, &file, "module.mod", BESIDE_ALL);
    failed = fault != nullptr;
    if (fault)
        printf("damage wide: %s\n", fault);
    memset(skip, 'm', sizeof(skip) - 1);
    skip[sizeof(skip) - 1] = '\0';
    (void)os_path_remove(from);
    fault = write_from(from, false) ? "the folder cannot be written"
        : run_input(give, root, nullptr, skip, BESIDE_ALL);
    if (fault)
        printf("damage long name: %s\n", fault);
    return (failed || fault != nullptr);
}

/* Gives to a folder that is not there, then from one that is not there. */
static int nowhere(beside_give_t give, const char *root)
{
    char from[512];
    char copy[512];
    char none[512];
    char bad[BESIDE_NAME];
    beside_world_t w = { .format = BESIDE_PE };
    os_file_info_t info;
    int failed;

    snprintf(from, sizeof(from), "%s/from", root);
    snprintf(copy, sizeof(copy), "%s/copy", root);
    snprintf(none, sizeof(none), "%s/none", root);
    give(from, "module.mod", none);
    failed = !os_get_file_info(none, &info);
    (void)os_path_remove(copy);
    failed |= os_folder_make(copy);
    give(none, "module.mod", copy);
    failed |= beside_check(&w, copy, bad, sizeof(bad)) != nullptr;
    if (failed)
        printf("damage: a folder that is not there got or gave a file\n");
    return (failed);
}

/*
** Runs each damaged module. Gives 1 if one of them fails the rule.
*/
int beside_damaged(beside_give_t give, const char *base)
{
    char root[512];
    char from[600];
    beside_file_t file = { .names = beside_imports, .count = 2, .seed = 1 };
    const char *fault = nullptr;
    int failed = 0;

    snprintf(root, sizeof(root), "%s/damaged", base);
    snprintf(from, sizeof(from), "%s/from", root);
    (void)os_path_remove(root);
    if (os_folder_make(root) || write_from(from, false))
        return (printf("damage: the folder cannot be written\n"), 1);
    for (size_t k = 0; k < sizeof(BESIDE_CASES) / sizeof(*BESIDE_CASES); k++) {
        file.format = BESIDE_CASES[k].format;
        file.damage = BESIDE_CASES[k].damage;
        fault = run_input(give, root, &file, "module.mod",
            BESIDE_CASES[k].expect);
        failed |= fault != nullptr;
        if (fault)
            printf("damage %zu: %s\n", k, fault);
    }
    for (int f = BESIDE_PE; f <= BESIDE_MACHO; f++)
        failed |= cut_all(give, root, (enum beside_format)f);
    failed |= wide_and_long(give, root) | nowhere(give, root);
    (void)os_path_remove(root);
    return (failed);
}
