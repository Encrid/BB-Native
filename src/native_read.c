/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "native_inside.h"

static int seek(FILE *f, uint64_t at)
{
#ifdef _WIN32
    return (_fseeki64(f, (int64_t)at, SEEK_SET));
#else
    return (fseek(f, (long)at, SEEK_SET));
#endif
}

size_t native_read_some(FILE *f, uint64_t at, void *to, size_t len)
{
    return (seek(f, at) ? 0 : fread(to, 1, len, f));
}

bool native_read_at(FILE *f, uint64_t at, void *to, size_t len)
{
    return (native_read_some(f, at, to, len) == len);
}
