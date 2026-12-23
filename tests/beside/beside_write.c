/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Writes the smallest library of each format that holds a list of imports:
** a PE file with an import table and a delay import table, an ELF file with
** DT_NEEDED entries, and a Mach-O file with load commands of libraries.
*/
#include <stdio.h>
#include <string.h>

#include "beside.h"

static uint8_t beside_bytes[65'536];

static void put32(size_t at, uint32_t v)
{
    memcpy(beside_bytes + at, &v, 4);
}

static void put64(size_t at, uint64_t v)
{
    memcpy(beside_bytes + at, &v, 8);
}

static size_t write_pe(char names[][BESIDE_NAME], uint32_t count,
    uint64_t seed)
{
    uint32_t delayed = (uint32_t)(seed % (count + 1));
    size_t table = 0x200;
    size_t delay = table + 20ull * (count - delayed + 1);
    size_t text = delay + 32ull * (delayed + 1);
    uint32_t k = 0;
    uint32_t imported = 0;

    memcpy(beside_bytes, "MZ", 2);
    put32(0x3c, 0x40);
    memcpy(beside_bytes + 0x40, "PE\0\0", 4);
    beside_bytes[0x44] = 0x64;
    beside_bytes[0x45] = 0x86;
    beside_bytes[0x46] = 1;
    beside_bytes[0x54] = 240;
    beside_bytes[0x58] = 0x0b;
    beside_bytes[0x59] = 0x02;
    put32(0x58 + 108, 16);
    put32(0x58 + 112 + 8, 0x1000 + (uint32_t)(table - 0x200));
    put32(0x58 + 112 + 104, 0x1000 + (uint32_t)(delay - 0x200));
    for (; k < count; k++) {
        if (k < count - delayed)
            put32(table + 20ull * imported++ + 12, 0x1000
                + (uint32_t)(text - 0x200));
        else {
            put32(delay + 32ull * (k - imported), 1);
            put32(delay + 32ull * (k - imported) + 4, 0x1000
                + (uint32_t)(text - 0x200));
        }
        memcpy(beside_bytes + text, names[k], strlen(names[k]) + 1);
        text += strlen(names[k]) + 1;
    }
    put32(0x148 + 8, (uint32_t)(text - 0x200));
    put32(0x148 + 12, 0x1000);
    put32(0x148 + 16, (uint32_t)(text - 0x200));
    put32(0x148 + 20, 0x200);
    return (text);
}

static size_t write_elf(char names[][BESIDE_NAME], uint32_t count)
{
    size_t dynamic = 64 + 2 * 56;
    size_t strings = dynamic + 16ull * (count + 2);
    size_t text = strings + 1;
    uint32_t k = 0;

    memcpy(beside_bytes, "\x7f" "ELF\x02\x01\x01", 7);
    put64(32, 64);
    beside_bytes[54] = 56;
    beside_bytes[56] = 2;
    put32(64, 1);
    put64(64 + 16, 0x10000);
    put32(64 + 56, 2);
    put64(64 + 56 + 8, dynamic);
    put64(64 + 56 + 32, 16ull * (count + 2));
    for (; k < count; k++) {
        put64(dynamic + 16ull * k, 1);
        put64(dynamic + 16ull * k + 8, text - strings);
        memcpy(beside_bytes + text, names[k], strlen(names[k]) + 1);
        text += strlen(names[k]) + 1;
    }
    put64(dynamic + 16ull * count, 5);
    put64(dynamic + 16ull * count + 8, 0x10000 + strings);
    put64(64 + 32, text);
    return (text);
}

static size_t write_macho(char names[][BESIDE_NAME], uint32_t count,
    uint64_t seed)
{
    size_t at = 32;
    uint32_t k = 0;
    size_t size;
    char name[BESIDE_NAME + 16];

    put32(0, 0xfeedfacf);
    put32(16, count);
    for (; k < count; k++) {
        snprintf(name, sizeof(name), "%s%s", (seed >> k) & 1 ? "@rpath/"
            : "", names[k]);
        size = (24 + strlen(name) + 1 + 7) & ~(size_t)7;
        put32(at, (seed >> (k + 7)) & 1 ? 0x80000018 : 0xc);
        put32(at + 4, (uint32_t)size);
        put32(at + 8, 24);
        memcpy(beside_bytes + at + 24, name, strlen(name) + 1);
        at += size;
    }
    put32(20, (uint32_t)(at - 32));
    return (at);
}

int beside_write(const char *path, enum beside_format format,
    char names[][BESIDE_NAME], uint32_t count, uint64_t seed)
{
    FILE *f = fopen(path, "wb");
    size_t len = 7;

    memset(beside_bytes, 0, sizeof(beside_bytes));
    if (format == BESIDE_PE)
        len = write_pe(names, count, seed);
    else if (format == BESIDE_ELF)
        len = write_elf(names, count);
    else if (format == BESIDE_MACHO)
        len = write_macho(names, count, seed);
    else
        memcpy(beside_bytes, "no lib\n", 7);
    if (!f || fwrite(beside_bytes, 1, len, f) != len)
        return (f ? fclose(f) | 1 : 1);
    return (fclose(f));
}
