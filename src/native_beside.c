/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "native_inside.h"

static bool same_name(const char *a, const char *b)
{
#if defined(_WIN32) || defined(__APPLE__)
    while (!NATIVE_CASED && *a
        && tolower((unsigned char)*a) == tolower((unsigned char)*b)) {
        a++;
        b++;
    }
#endif
    return (!strcmp(a, b));
}

static bool among(char names[][NATIVE_IMPORT_NAME], uint32_t count,
    const char *name)
{
    uint32_t k = 0;

    while (k < count && !same_name(names[k], name))
        k++;
    return (k < count);
}

static void read_one(native_given_t *g, const char *folder, const char *name)
{
    backend_err_t err = {};
    char *path = native_join(folder, name, &err);

    g->full = g->full || !path || native_read_imports(path, &g->im);
    for (uint32_t k = 0; !g->full && k < g->im.count; k++) {
        g->full = g->wanted_count >= NATIVE_IMPORTS;
        if (!g->full && !among(g->wanted, g->wanted_count, g->im.names[k]))
            snprintf(g->wanted[g->wanted_count++], NATIVE_IMPORT_NAME, "%s",
                g->im.names[k]);
    }
    free(path);
}

static uint32_t give_wanted(native_given_t *g, const char *from,
    const char *folder)
{
    os_folder_t *f = g->wanted_count ? os_folder_open(from) : nullptr;
    bool is_folder = false;
    const char *name = f ? os_folder_read_entry(f, &is_folder) : nullptr;
    uint32_t first = g->given_count;

    for (; name && !g->full; name = os_folder_read_entry(f, &is_folder)) {
        if (is_folder || !native_is_library(name)
            || !among(g->wanted, g->wanted_count, name)
            || among(g->given, g->given_count, name))
            continue;
        g->full = g->given_count >= NATIVE_IMPORTS;
        if (!g->full && native_give_one(from, folder, name))
            snprintf(g->given[g->given_count++], NATIVE_IMPORT_NAME, "%s",
                name);
    }
    os_folder_close(f);
    return (g->given_count - first);
}

void native_give_beside(const char *from, const char *skip,
    const char *folder)
{
    native_given_t *g = calloc(1, sizeof(*g));
    uint32_t first = 1;

    if (g) {
        g->im.names = g->read;
        snprintf(g->given[g->given_count++], NATIVE_IMPORT_NAME, "%s", skip);
        g->full = NATIVE_EVERY;
        read_one(g, folder, skip);
    }
    while (g && !g->full && give_wanted(g, from, folder))
        for (; !NATIVE_SHALLOW && first < g->given_count; first++)
            read_one(g, from, g->given[first]);
    if (!g || g->full)
        native_give_all(from, skip, folder);
    free(g);
}
