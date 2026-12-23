/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "native_inside.h"

#if (defined(NATIVE_CUT_CASE) || defined(NATIVE_CUT_LINK)) \
    && !defined(NATIVE_TEST_BUILD)
    #error NATIVE_CUT_* is for the test build of BB-Native only
#endif
#ifdef NATIVE_CUT_CASE
constexpr bool NATIVE_CASED = true;
#else
constexpr bool NATIVE_CASED = false;
#endif
#ifdef NATIVE_CUT_LINK
constexpr bool NATIVE_ANY_LINK = true;
#else
constexpr bool NATIVE_ANY_LINK = false;
#endif

#if defined(_WIN32)
constexpr char LIBRARY[] = ".dll";
constexpr bool FOLDS = true;
#elif defined(__APPLE__)
constexpr char LIBRARY[] = ".dylib";
constexpr bool FOLDS = true;
#else
constexpr char LIBRARY[] = ".so";
constexpr bool FOLDS = false;
#endif

bool native_same_name(const char *a, const char *b)
{
    while (FOLDS && !NATIVE_CASED && *a
        && tolower((unsigned char)*a) == tolower((unsigned char)*b)) {
        a++;
        b++;
    }
    return (!strcmp(a, b));
}

bool native_is_library(const char *name)
{
    size_t len = strlen(name);
    size_t suffix = sizeof(LIBRARY) - 1;

#if defined(__linux__)
    if (!NATIVE_CASED && strstr(name, ".so."))
        return (true);
#endif
    return (len > suffix && native_same_name(name + len - suffix, LIBRARY));
}

bool native_give_one(const char *from, const char *folder, const char *name)
{
    backend_err_t err = {};
    char *source = native_join(from, name, &err);
    char *to = source ? native_join(folder, name, &err) : nullptr;
    os_file_info_t info;
    bool given = to && !os_get_file_info(to, &info);

    if (to && !given) {
        given = !os_file_link(source, to)
            && (NATIVE_ANY_LINK || !os_get_file_info(to, &info));
        if (!given)
            (void)os_path_remove(to);
        given = given || !native_copy_file(source, to);
    }
    free(source);
    free(to);
    return (given);
}

void native_give_all(const char *from, const char *skip, const char *folder)
{
    os_folder_t *f = os_folder_open(from);
    bool is_folder = false;
    const char *name = f ? os_folder_read_entry(f, &is_folder) : nullptr;

    for (; name; name = os_folder_read_entry(f, &is_folder))
        if (!is_folder && strcmp(name, skip) && native_is_library(name))
            (void)native_give_one(from, folder, name);
    os_folder_close(f);
}
