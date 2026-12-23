/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "native_inside.h"

static uint64_t pe_offset(FILE *f, const native_pe_map_t *map, uint32_t rva)
{
    uint32_t s[4];
    uint32_t k = 0;

    while (k < map->count && k < 96) {
        if (!native_read_at(f, map->sections + 40ull * k + 8, s, sizeof(s)))
            return (0);
        if (rva >= s[1] && rva - s[1] < s[2])
            return ((uint64_t)s[3] + rva - s[1]);
        k++;
    }
    return (0);
}

static void pe_names(native_imports_t *im, const native_pe_map_t *map,
    uint32_t rva, uint32_t size)
{
    uint64_t at = rva ? pe_offset(im->f, map, rva) : 0;
    uint32_t entry[8];
    uint32_t k = 0;
    uint32_t name;

    while (at && k < NATIVE_IMPORTS
        && native_read_at(im->f, at + (uint64_t)size * k, entry, size)) {
        name = size == 20 ? entry[3] : entry[1];
        if (!name || (size == 32 && !(entry[0] & 1)))
            return;
        native_add_import(im, pe_offset(im->f, map, name));
        k++;
    }
}

int native_imports_pe(native_imports_t *im)
{
    uint32_t e = 0;
    uint16_t coff[10];
    uint16_t magic = 0;
    uint32_t dirs[29] = {};
    native_pe_map_t map = {};

    if (!native_read_at(im->f, 0x3c, &e, 4)
        || !native_read_at(im->f, e + 4ull, coff, sizeof(coff))
        || !native_read_at(im->f, e + 24ull, &magic, 2)
        || (magic != 0x10b && magic != 0x20b))
        return (1);
    map.sections = e + 24ull + coff[8];
    map.count = coff[1];
    if (!native_read_at(im->f, e + 24ull + (magic == 0x20b ? 108 : 92), dirs,
        sizeof(dirs)))
        return (1);
    pe_names(im, &map, dirs[0] > 1 ? dirs[3] : 0, 20);
    pe_names(im, &map, dirs[0] > 13 ? dirs[27] : 0, 32);
    return (0);
}
