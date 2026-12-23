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

void native_read_one(native_given_t *g, const char *folder, const char *name)
{
    backend_err_t err = {};
    char *path = native_join(folder, name, &err);

    g->full = g->full || !path || native_read_imports(path, &g->im);
    for (uint32_t k = 0; !g->full && k < g->im.count; k++) {
        if (among(g->wanted, g->wanted_count, g->im.names[k]))
            continue;
        g->full = g->wanted_count >= NATIVE_IMPORTS;
        if (!g->full)
            snprintf(g->wanted[g->wanted_count++], NATIVE_IMPORT_NAME, "%s",
                g->im.names[k]);
    }
    free(path);
}

uint32_t native_wanted_at(const native_given_t *g, const char *name)
{
    uint32_t k = 0;

    while (k < g->wanted_count && (g->files[k][0]
        || !same_name(g->wanted[k], name)))
        k++;
    return (k);
}
