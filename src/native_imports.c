/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "native_inside.h"

bool native_read_at(FILE *f, uint64_t at, void *to, size_t len)
{
    if (at > (uint64_t)LONG_MAX || fseek(f, (long)at, SEEK_SET))
        return (false);
    return (fread(to, 1, len, f) == len);
}

void native_add_import(native_imports_t *im, uint64_t at)
{
    char name[NATIVE_IMPORT_NAME] = {};
    size_t got = 0;
    const char *base;

    if (im->count >= NATIVE_IMPORTS || at > (uint64_t)LONG_MAX
        || fseek(im->f, (long)at, SEEK_SET))
        return;
    got = fread(name, 1, sizeof(name) - 1, im->f);
    name[got] = '\0';
    base = strrchr(name, '/') ? strrchr(name, '/') + 1 : name;
    base = strrchr(base, '\') ? strrchr(base, '\') + 1 : base;
    if (*base && strlen(name) < sizeof(name) - 1)
        snprintf(im->names[im->count++], NATIVE_IMPORT_NAME, "%s", base);
}

static int (*reader(const unsigned char *magic))(native_imports_t *)
{
    if (magic[0] == 'M' && magic[1] == 'Z')
        return (native_imports_pe);
    if (!memcmp(magic, "\x7f" "ELF", 4))
        return (native_imports_elf);
    if (!memcmp(magic, "\xcf\xfa\xed\xfe", 4))
        return (native_imports_macho);
    return (nullptr);
}

int native_read_imports(const char *path, native_imports_t *im)
{
    unsigned char magic[4] = {};
    int (*read)(native_imports_t *) = nullptr;
    int failed = 1;

    im->count = 0;
    im->f = fopen(path, "rb");
    if (im->f && native_read_at(im->f, 0, magic, sizeof(magic)))
        read = reader(magic);
    if (read)
        failed = read(im);
    if (im->f)
        (void)fclose(im->f);
    im->f = nullptr;
    return (failed);
}
