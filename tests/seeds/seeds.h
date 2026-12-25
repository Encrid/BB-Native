/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The seeds of a rule case. The harness gives the path of a file in {seeds}:
** 1 whole number on each line, the fixed seeds of the case and then the
** seeds of --seeds. A rule program reads them 1 time, then runs its rows.
*/
#ifndef SEEDS_H
    #define SEEDS_H

    #include <errno.h>
    #include <stdint.h>
    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>

constexpr uint32_t SEEDS_MOST = 4'096;

/* The seeds that seeds_read read, and their count. */
typedef struct {
    uint64_t at[SEEDS_MOST];
    uint32_t count;
} seeds_t;

/*
** Reads the seeds of the file at path into s. Gives false when the file
** cannot be read, holds a word that is not a whole number below 2^64 of at
** most 30 digits, holds no seed, or holds more than SEEDS_MOST seeds.
*/
static inline bool seeds_read(seeds_t *s, const char *path)
{
    FILE *f = fopen(path, "r");
    char word[32];
    char *end = nullptr;
    bool good = f != nullptr;

    s->count = 0;
    while (good && fscanf(f, "%31s", word) == 1) {
        good = s->count < SEEDS_MOST && *word >= '0' && *word <= '9';
        errno = 0;
        if (good)
            s->at[s->count++] = strtoull(word, &end, 10);
        good = good && !*end && errno != ERANGE && strlen(word) < 31;
    }
    if (f)
        (void)fclose(f);
    return (good && s->count > 0);
}

#endif
