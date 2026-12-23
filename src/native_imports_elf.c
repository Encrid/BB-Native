/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "native_inside.h"

static bool elf_head(FILE *f, const native_elf_heads_t *h, uint16_t k,
    uint64_t *p)
{
    uint32_t type = 0;
    bool read = native_read_at(f, h->at + (uint64_t)h->size * k, &type, 4)
        && native_read_at(f, h->at + (uint64_t)h->size * k + 8, p, 48);

    p[6] = read ? type : 0;
    return (read);
}

static uint64_t elf_offset(FILE *f, const native_elf_heads_t *h,
    uint64_t address)
{
    uint64_t p[7];
    uint16_t k = 0;

    while (k < h->count) {
        (void)elf_head(f, h, k++, p);
        if (p[6] == 1 && address >= p[1] && address - p[1] < p[3])
            return (p[0] + address - p[1]);
    }
    return (0);
}

static int elf_needed(native_imports_t *im, const native_elf_heads_t *h,
    const uint64_t *dynamic)
{
    uint64_t needed[NATIVE_IMPORTS + 1];
    uint64_t d[2] = { 1, 0 };
    uint64_t table = 0;
    uint32_t count = 0;
    uint64_t k = 0;
    bool read = true;

    while (read && d[0] && k < dynamic[3] / 16) {
        read = native_read_at(im->f, dynamic[0] + 16 * k++, d, sizeof(d));
        if (d[0] == 1 && count <= NATIVE_IMPORTS)
            needed[count++] = d[1];
        table = d[0] == 5 ? d[1] : table;
    }
    table = table ? elf_offset(im->f, h, table) : 0;
    im->full = im->full || (count && !table);
    for (k = 0; table && k < count; k++)
        native_add_import(im, table + needed[k]);
    return (d[0] != 0 || !read);
}

int native_imports_elf(native_imports_t *im)
{
    unsigned char ident[6] = {};
    native_elf_heads_t h = {};
    uint64_t p[7];
    uint16_t k = 0;
    bool read = true;

    if (!native_read_at(im->f, 0, ident, sizeof(ident)) || ident[4] != 2
        || ident[5] != 1 || !native_read_at(im->f, 32, &h.at, 8)
        || !native_read_at(im->f, 54, &h.size, 2)
        || !native_read_at(im->f, 56, &h.count, 2) || h.size < 56)
        return (1);
    while (read && k < h.count) {
        read = elf_head(im->f, &h, k++, p);
        if (read && p[6] == 2)
            return (elf_needed(im, &h, p));
    }
    return (!read);
}
