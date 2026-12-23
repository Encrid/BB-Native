/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "native_inside.h"

static bool macho_loads(uint32_t cmd)
{
    return (cmd == 0xc || cmd == 0x20 || cmd == 0x80000018
        || cmd == 0x8000001f || cmd == 0x80000023);
}

int native_imports_macho(native_imports_t *im)
{
    uint32_t count = 0;
    uint32_t cmd[3];
    uint64_t at = 32;
    uint32_t k = 0;

    if (!native_read_at(im->f, 16, &count, 4))
        return (1);
    while (k < count && native_read_at(im->f, at, cmd, sizeof(cmd))
        && cmd[1] >= 12) {
        im->full = im->full || (macho_loads(cmd[0])
            && (cmd[2] < 12 || cmd[2] >= cmd[1]));
        if (macho_loads(cmd[0]))
            native_add_import(im, at + cmd[2]);
        at += cmd[1];
        k++;
    }
    return (k < count);
}
