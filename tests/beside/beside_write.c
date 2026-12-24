/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Writes the smallest library of each format that holds a list of imports:
** a PE file with an import table and a delay import table, an ELF file with
** DT_NEEDED entries, and a Mach-O file with load commands of libraries. A
** damage of beside.h changes one field, or cuts the file short, so that the
** reader must give up, or must read a rarer form that is still whole.
*/
#include <stdio.h>
#include <string.h>

#include "beside.h"

static uint8_t beside_bytes[65'536];
static char beside_names[BESIDE_MANY][BESIDE_NAME];
size_t beside_end;

static void put32(size_t at, uint32_t v)
{
    memcpy(beside_bytes + at, &v, 4);
}

static void put64(size_t at, uint64_t v)
{
    memcpy(beside_bytes + at, &v, 8);
}

static uint64_t mix(uint64_t seed, uint32_t k)
{
    uint64_t z = seed * 0x9E37'79B9'7F4A'7C15ull + k;

    z = (z ^ (z >> 30)) * 0xBF58'476D'1CE4'E5B9ull;
    return (z ^ (z >> 31));
}

/*
** The names of a file: its own, then for BESIDE_MANY and BESIDE_WIDE names of
** no file, so that the list passes NATIVE_IMPORTS, or nearly does.
*/
static uint32_t all_names(const beside_file_t *file)
{
    uint32_t count = file->count;
    uint32_t most = file->damage == BESIDE_LONG ? BESIDE_MANY
        : file->damage == BESIDE_WIDE ? 200 : count;

    for (uint32_t k = 0; k < count; k++)
        snprintf(beside_names[k], BESIDE_NAME, "%s", file->names[k]);
    for (; count < most; count++)
        snprintf(beside_names[count], BESIDE_NAME, "w%llu_%u" BESIDE_LIBRARY,
            (unsigned long long)file->seed, count);
    return (count);
}

static void pe_section(size_t data, enum beside_damage damage)
{
    uint32_t size = (uint32_t)(data - 0x200);

    put32(0x148 + 8, damage == BESIDE_NO_VSIZE ? 0 : damage == BESIDE_BIG_VSIZE
        ? size + 0x1000 : size);
    put32(0x148 + 12, 0x1000);
    put32(0x148 + 16, size + 16);
    put32(0x148 + 20, 0x200);
}

/*
** Tells how a PE file names the import k: 1 as a forward of its exports, 2 by
** a name with no suffix, and 0 by its whole name. The loader of Windows adds
** ".dll" in the first 2 ways, so they are for a name that ends with it.
*/
int beside_way(const char *name, uint64_t seed, uint32_t k)
{
    const char *dot = strchr(name, '.');
    uint64_t pick = mix(seed, k + 200) % 6;

    if (!dot || !native_same_name(dot, ".dll") || pick > 1)
        return (0);
    return (pick ? 1 : 2);
}

static int pe_way(const beside_file_t *file, uint32_t k)
{
    if ((file->damage == BESIDE_DOTTED && !k)
        || (file->damage == BESIDE_PART_FORWARD && k == 1))
        return (1);
    if (file->damage != BESIDE_WHOLE && file->damage != BESIDE_CUT)
        return (0);
    return (beside_way(beside_names[k], file->seed, k));
}

/* The text of the forwards that a damage adds, or nullptr if it adds none. */
static const char *pe_forward(enum beside_damage damage)
{
    static char text[301];

    memset(text, 'a', sizeof(text) - 1);
    return (damage == BESIDE_FLOOD || damage == BESIDE_FAR_FORWARD ? "gone.f"
        : damage == BESIDE_LONG_FORWARD ? text
        : damage == BESIDE_PATH_FORWARD ? "x/s0.f"
        : damage == BESIDE_HIGH_FORWARD ? "\xe9.f"
        : damage == BESIDE_PART_FORWARD ? "s10.f" : nullptr);
}

/*
** Writes the table of exports at a place: 1 function of the file, then the
** forwards of a damage, then 1 forward for each import of way 1. It gives the
** end of the table.
*/
static size_t pe_exports(const beside_file_t *file, uint32_t count, size_t at)
{
    size_t text = at + 40 + 4;
    uint32_t functions = 1;
    enum beside_damage d = file->damage;
    const char *forward = pe_forward(d);
    uint32_t more = d == BESIDE_FLOOD ? NATIVE_FORWARDS + 1 : forward ? 2 : 0;

    for (uint32_t k = 0; k < count; k++)
        text += pe_way(file, k) == 1 ? 4 : 0;
    text += 4ull * more;
    put32(at + 40, 0x1000);
    while (functions <= more)
        put32(at + 40 + 4ull * functions++, d == BESIDE_FAR_FORWARD
            ? 0x10'0000 : 0x1000 + (uint32_t)(text - 0x200));
    if (forward) {
        memcpy(beside_bytes + text, forward, strlen(forward) + 1);
        text += strlen(forward) + 1;
    }
    for (uint32_t k = 0; k < count; k++) {
        if (pe_way(file, k) != 1)
            continue;
        put32(at + 40 + 4ull * functions++, 0x1000 + (uint32_t)(text - 0x200));
        text += (size_t)snprintf((char *)beside_bytes + text, BESIDE_NAME + 4,
            "%.*s.f%u", (int)(file->damage == BESIDE_DOTTED
            ? strlen(beside_names[k]) : strcspn(beside_names[k], ".")),
            beside_names[k], k) + 1;
    }
    put32(at + 20, d == BESIDE_NO_FUNCTIONS ? 0 : functions);
    put32(at + 28, d == BESIDE_FAR_FUNCTIONS ? 0x10
        : 0x1000 + (uint32_t)(at + 40 - 0x200));
    put32(0x58 + 112, file->damage == BESIDE_FAR_EXPORT ? 0x10
        : 0x1000 + (uint32_t)(at - 0x200));
    put32(0x58 + 116, d == BESIDE_FAR_FORWARD ? 0x20'0000
        : (uint32_t)(text - at));
    return (text);
}

static size_t write_pe(const beside_file_t *file, uint32_t count)
{
    enum beside_damage d = file->damage;
    uint32_t delayed = d == BESIDE_LONG ? 0
        : (uint32_t)(file->seed % (count + 1));
    size_t table = 0x200;
    size_t delay = table + 20ull * (count - delayed + 1);
    size_t text = delay + 32ull * (delayed + 1);
    uint32_t imported = 0;
    uint32_t late = 0;
    char name[BESIDE_NAME + 4];
    int way;

    memcpy(beside_bytes, "MZ", 2);
    put32(0x3c, 0x40);
    memcpy(beside_bytes + 0x40, d == BESIDE_NO_SIGN ? "PX\0\0" : "PE\0\0", 4);
    beside_bytes[0x44] = 0x64;
    beside_bytes[0x45] = 0x86;
    beside_bytes[0x46] = d == BESIDE_SECTIONS ? NATIVE_SECTIONS + 1 : 1;
    beside_bytes[0x54] = 240;
    beside_bytes[0x58] = 0x0b;
    beside_bytes[0x59] = d == BESIDE_PE32 ? 0x01 : 0x02;
    put32(0x58 + 108, d == BESIDE_NO_DIRS ? 0 : d == BESIDE_FEW_DIRS ? 2 : 16);
    put32(0x58 + 112 + 8, d == BESIDE_FAR_TABLE ? 0x10
        : 0x1000 + (uint32_t)(table - 0x200));
    put32(0x58 + 112 + 104, 0x1000 + (uint32_t)(delay - 0x200));
    for (uint32_t k = 0; k < count; k++) {
        uint32_t place = d == BESIDE_FAR_NAME && !k ? 0x10'0000
            : 0x1000 + (uint32_t)(text - 0x200);

        way = pe_way(file, k);
        if (way == 1)
            continue;
        if (k < count - delayed)
            put32(table + 20ull * imported++ + 12, place);
        else {
            put32(delay + 32ull * late, d != BESIDE_OLD_DELAY);
            put32(delay + 32ull * late++ + 4, place);
        }
        snprintf(name, sizeof(name), "%s%s", mix(file->seed, k + 100) & 1
            ? "x\\" : "", beside_names[k]);
        if (way == 2)
            *strrchr(name, '.') = '\0';
        if (d == BESIDE_HIGH_BYTE && !k)
            name[0] = (char)0xe9;
        if (d == BESIDE_LONG_BARE && !k) {
            memset(beside_bytes + text, 'b', NATIVE_IMPORT_NAME - 3);
            text += NATIVE_IMPORT_NAME - 2;
            continue;
        }
        memcpy(beside_bytes + text, name, strlen(name) + 1);
        text += strlen(name) + 1;
    }
    text = pe_exports(file, count, text);
    if (d == BESIDE_END_TABLE)
        put32(0x58 + 112 + 8, 0x1000 + (uint32_t)(text - 0x204));
    pe_section(text, d);
    beside_end = text;
    return (text);
}

static size_t write_elf(const beside_file_t *file, uint32_t count)
{
    enum beside_damage d = file->damage;
    size_t dynamic = 64 + 2 * 56;
    size_t strings = dynamic + 16ull * (count + 2);
    size_t text = strings + 1;
    uint64_t base = d == BESIDE_LOW_STRTAB ? 0x100 : 0x10000;

    memcpy(beside_bytes, "\x7f" "ELF\x02\x01\x01", 7);
    beside_bytes[4] = d == BESIDE_ELF32 ? 1 : 2;
    beside_bytes[5] = d == BESIDE_BIG ? 2 : 1;
    put64(32, 64);
    beside_bytes[54] = d == BESIDE_SMALL_HEAD ? 32 : 56;
    beside_bytes[56] = 2;
    put32(64, 1);
    put64(64 + 8, d == BESIDE_FAR_SEGMENT ? 1ull << 63 : 0);
    put64(64 + 16, 0x10000);
    put32(64 + 56, d == BESIDE_STATIC ? 3 : 2);
    put64(64 + 56 + 8, dynamic);
    put64(64 + 56 + 32, 16ull * (count + (d == BESIDE_NO_NULL ? 1 : 2)));
    for (uint32_t k = 0; k < count; k++) {
        put64(dynamic + 16ull * k, 1);
        put64(dynamic + 16ull * k + 8, text - strings);
        memcpy(beside_bytes + text, beside_names[k],
            strlen(beside_names[k]) + 1);
        text += strlen(beside_names[k]) + 1;
    }
    put64(dynamic + 16ull * count, d == BESIDE_NO_STRTAB ? 0x6fff'fef5 : 5);
    put64(dynamic + 16ull * count + 8, base + strings);
    put64(64 + 32, d == BESIDE_HIGH_STRTAB ? strings : text);
    beside_end = text;
    return (text);
}

static size_t write_macho(const beside_file_t *file, uint32_t count)
{
    static const uint32_t kinds[5] = { 0xc, 0x20, 0x8000'0018, 0x8000'001f,
        0x8000'0023 };
    enum beside_damage d = file->damage;
    size_t at = 32 + 24;
    size_t size;
    char name[BESIDE_NAME + 16];

    put32(0, 0xfeedfacf);
    put32(16, count + 1);
    put32(32, 0x1b);
    put32(36, 24);
    for (uint32_t k = 0; k < count; k++) {
        snprintf(name, sizeof(name), "%s%s", (k < 64 && (file->seed >> k) & 1)
            || (d == BESIDE_DIR_NAME && !k) ? "@rpath/" : "",
            d == BESIDE_DIR_NAME && !k ? "" : beside_names[k]);
        size = (24 + strlen(name) + 1 + 7) & ~(size_t)7;
        put32(at, kinds[mix(file->seed, k) % 5]);
        put32(at + 4, d == BESIDE_SMALL_CMD && !k ? 8 : (uint32_t)size);
        put32(at + 8, d == BESIDE_LOW_NAME && !k ? 0 : d == BESIDE_HIGH_NAME
            && !k ? (uint32_t)size : 24);
        memcpy(beside_bytes + at + 24, name, strlen(name) + 1);
        beside_end = at + 24 + strlen(name) + 1;
        at += size;
    }
    put32(20, (uint32_t)(at - 32));
    return (at);
}

int beside_put(const char *path, const beside_file_t *file)
{
    FILE *f = fopen(path, "wb");
    uint32_t count = all_names(file);
    size_t len = 7;

    memset(beside_bytes, 0, sizeof(beside_bytes));
    beside_end = 32;
    if (file->format == BESIDE_PE)
        len = write_pe(file, count);
    else if (file->format == BESIDE_ELF)
        len = write_elf(file, count);
    else if (file->format == BESIDE_MACHO)
        len = write_macho(file, count);
    else
        memcpy(beside_bytes, file->seed & 1 ? "Mo lib\n" : "no lib\n", 7);
    len = file->damage == BESIDE_CUT && file->cut < len ? file->cut : len;
    if (!f || fwrite(beside_bytes, 1, len, f) != len)
        return (f ? fclose(f) | 1 : 1);
    return (fclose(f));
}

int beside_write(const char *path, enum beside_format format,
    char names[][BESIDE_NAME], uint32_t count, uint64_t seed)
{
    beside_file_t file = { .format = format, .names = names, .count = count,
        .seed = seed };

    return (beside_put(path, &file));
}
