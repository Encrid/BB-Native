/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "native_inside.h"

#if (defined(NATIVE_CUT_FORWARD) || defined(NATIVE_CUT_BARE)) \
    && !defined(NATIVE_TEST_BUILD)
    #error NATIVE_CUT_* is for the test build of BB-Native only
#endif
#ifdef NATIVE_CUT_FORWARD
constexpr bool NATIVE_NO_FORWARD = true;
#else
constexpr bool NATIVE_NO_FORWARD = false;
#endif
#ifdef NATIVE_CUT_BARE
constexpr bool NATIVE_BARE = true;
#else
constexpr bool NATIVE_BARE = false;
#endif

constexpr uint32_t PE_BLOCK = 256;

void native_add_suffix(native_imports_t *im)
{
    char *name = im->count ? im->names[im->count - 1] : nullptr;
    size_t len = name ? strlen(name) : 0;

    if (im->full || !name || strchr(name, '.') || NATIVE_BARE)
        return;
    im->full = len + sizeof(".dll") > NATIVE_IMPORT_NAME;
    if (!im->full)
        snprintf(name + len, NATIVE_IMPORT_NAME - len, ".dll");
}

static bool add_forward(native_imports_t *im, uint64_t at)
{
    char text[NATIVE_IMPORT_NAME] = {};
    size_t got = at ? native_read_some(im->f, at, text, sizeof(text)) : 0;
    char *dot = memchr(text, '\0', got) ? strrchr(text, '.') : nullptr;
    size_t len = dot ? (size_t)(dot - text) : 0;
    uint32_t k = 0;

    if (!len || memchr(text, '.', len) || strpbrk(text, "/\\"))
        return (false);
    while (k < im->count && (strncmp(im->names[k], text, len)
        || strcmp(im->names[k] + len, ".dll")))
        k++;
    if (k < im->count)
        return (true);
    native_add_import(im, at);
    if (im->full)
        return (false);
    im->names[k][len] = '\0';
    native_add_suffix(im);
    return (!im->full);
}

static bool add_forwards(native_imports_t *im, const native_pe_map_t *map,
    uint64_t at, uint32_t count)
{
    uint32_t block[PE_BLOCK] = {};
    uint32_t forwards = 0;
    uint32_t left;

    for (uint32_t k = 0; k < count; k++) {
        left = count - k < PE_BLOCK ? count - k : PE_BLOCK;
        if (k % PE_BLOCK == 0 && !native_read_at(im->f, at + 4ull * k, block,
            4ull * left))
            return (false);
        if (block[k % PE_BLOCK] - map->exports >= map->exports_size)
            continue;
        if (++forwards > NATIVE_FORWARDS || !add_forward(im,
            native_pe_offset(im->f, map, block[k % PE_BLOCK])))
            return (false);
    }
    return (true);
}

bool native_pe_forwards(native_imports_t *im, const native_pe_map_t *map)
{
    uint64_t at = map->exports ? native_pe_offset(im->f, map, map->exports) : 0;
    uint32_t head[8] = {};

    if (!map->exports || NATIVE_NO_FORWARD)
        return (true);
    if (!at || !native_read_at(im->f, at, head, sizeof(head)))
        return (false);
    at = head[5] ? native_pe_offset(im->f, map, head[7]) : 0;
    if (head[5] && !at)
        return (false);
    return (add_forwards(im, map, at, head[5]));
}
