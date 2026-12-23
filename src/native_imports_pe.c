/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "native_inside.h"

uint64_t native_pe_offset(FILE *f, const native_pe_map_t *map, uint32_t rva)
{
    uint32_t s[4];
    uint32_t k = 0;
    uint32_t size;

    while (k < map->count) {
        if (!native_read_at(f, map->sections + 40ull * k + 8, s, sizeof(s)))
            return (0);
        size = s[0] && s[0] < s[2] ? s[0] : s[2];
        if (rva >= s[1] && rva - s[1] < size)
            return ((uint64_t)s[3] + rva - s[1]);
        k++;
    }
    return (0);
}

static bool pe_names(native_imports_t *im, const native_pe_map_t *map,
    uint32_t rva, uint32_t size)
{
    uint64_t at = rva ? native_pe_offset(im->f, map, rva) : 0;
    uint32_t entry[8];
    uint32_t k = 0;
    uint32_t name;

    if (rva && !at)
        return (false);
    while (at && k <= NATIVE_IMPORTS
        && native_read_at(im->f, at + (uint64_t)size * k, entry, size)) {
        name = size == 20 ? entry[3] : entry[1];
        if (!name)
            return (true);
        if (size == 32 && !(entry[0] & 1))
            return (false);
        native_add_import(im, native_pe_offset(im->f, map, name));
        native_add_suffix(im);
        k++;
    }
    return (!at);
}

int native_imports_pe(native_imports_t *im)
{
    uint32_t e = 0;
    uint16_t coff[10];
    uint16_t magic = 0;
    uint32_t dirs[29] = {};
    native_pe_map_t map = {};
    char sign[4] = {};

    if (!native_read_at(im->f, 0x3c, &e, 4)
        || !native_read_at(im->f, e, sign, sizeof(sign))
        || memcmp(sign, "PE\0\0", 4)
        || !native_read_at(im->f, e + 4ull, coff, sizeof(coff))
        || !native_read_at(im->f, e + 24ull, &magic, 2) || magic != 0x20b
        || !native_read_at(im->f, e + 24ull + 108, dirs, sizeof(dirs)))
        return (1);
    map = (native_pe_map_t){ e + 24ull + coff[8], coff[1],
        dirs[0] ? dirs[1] : 0, dirs[2] };
    if (map.count > NATIVE_SECTIONS || !native_pe_forwards(im, &map)
        || !pe_names(im, &map, dirs[0] > 1 ? dirs[3] : 0, 20))
        return (1);
    return (!pe_names(im, &map, dirs[0] > 13 ? dirs[27] : 0, 32));
}
