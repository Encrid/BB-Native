/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "native_inside.h"

#if (defined(NATIVE_CUT_EVERY) || defined(NATIVE_CUT_SHALLOW)) \
    && !defined(NATIVE_TEST_BUILD)
    #error NATIVE_CUT_* is for the test build of BB-Native only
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

static uint32_t give_wanted(native_given_t *g, const char *from,
    const char *folder)
{
    os_folder_t *f = os_folder_open(from);
    bool is_folder = false;
    const char *name = f ? os_folder_read_entry(f, &is_folder) : nullptr;
    uint32_t given = 0;
    uint32_t k = 0;

    for (; name; name = os_folder_read_entry(f, &is_folder)) {
        k = native_wanted_at(g, name);
        if (is_folder || k == g->wanted_count || !native_is_library(name)
            || !native_give_one(from, folder, name))
            continue;
        snprintf(g->files[k], NATIVE_IMPORT_NAME, "%s", name);
        given++;
    }
    os_folder_close(f);
    return (given);
}

static void read_given(native_given_t *g, const char *from)
{
    for (uint32_t k = 1; !NATIVE_SHALLOW && k < g->wanted_count; k++)
        if (g->files[k][0] && !g->done[k]) {
            g->done[k] = true;
            native_read_one(g, from, g->files[k]);
        }
}

void native_give_beside(const char *from, const char *skip,
    const char *folder)
{
    native_given_t *g = calloc(1, sizeof(*g));

    if (g) {
        g->im.names = g->read;
        snprintf(g->wanted[0], NATIVE_IMPORT_NAME, "%s", skip);
        snprintf(g->files[0], NATIVE_IMPORT_NAME, "%s", skip);
        g->wanted_count = 1;
        g->full = NATIVE_EVERY;
        native_read_one(g, folder, skip);
    }
    while (g && !g->full && give_wanted(g, from, folder))
        read_given(g, from);
    if (!g || g->full)
        native_give_all(from, skip, folder);
    free(g);
}
