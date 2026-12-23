/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "native_inside.h"

void native_add_import(native_imports_t *im, uint64_t at)
{
    char name[NATIVE_IMPORT_NAME] = {};
    size_t got = at ? native_read_some(im->f, at, name, sizeof(name)) : 0;
    const char *end = memchr(name, '\0', got);
    const char *base = name;
    bool plain = true;

    for (const char *c = name; end && c < end; c++) {
        base = *c == '/' || *c == '\\' ? c + 1 : base;
        plain = plain && (unsigned char)*c < 0x80;
    }
    im->full = im->full || !end || !*base || !plain
        || im->count >= NATIVE_IMPORTS;
    if (!im->full)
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

static FILE *open_read(const char *path)
{
#ifdef _WIN32
    wchar_t wide[1'024];

    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, wide,
        (int)(sizeof(wide) / sizeof(*wide))))
        return (nullptr);
    return (_wfopen(wide, L"rb"));
#else
    return (fopen(path, "rb"));
#endif
}

int native_read_imports(const char *path, native_imports_t *im)
{
    unsigned char magic[4] = {};
    int (*read)(native_imports_t *) = nullptr;
    int failed = 1;

    im->count = 0;
    im->full = false;
    im->f = open_read(path);
    if (im->f && native_read_at(im->f, 0, magic, sizeof(magic)))
        read = reader(magic);
    if (read)
        failed = read(im) || im->full;
    if (im->f)
        (void)fclose(im->f);
    im->f = nullptr;
    return (failed);
}
