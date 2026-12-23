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

    #include <stdint.h>
    #include <stdio.h>

constexpr uint32_t SEEDS_MOST = 4'096;

/* The seeds that seeds_read read, and their count. */
typedef struct {
    uint64_t at[SEEDS_MOST];
    uint32_t count;
} seeds_t;

/*
** Reads the seeds of the file at path into s. Gives false when the file
** cannot be read, holds no seed, or holds more than SEEDS_MOST seeds.
*/
static inline bool seeds_read(seeds_t *s, const char *path)
{
    FILE *f = fopen(path, "r");
    unsigned long long one;

    s->count = 0;
    if (!f)
        return (false);
    while (s->count <= SEEDS_MOST && fscanf(f, "%llu", &one) == 1) {
        if (s->count < SEEDS_MOST)
            s->at[s->count] = one;
        s->count++;
    }
    (void)fclose(f);
    return (s->count > 0 && s->count <= SEEDS_MOST);
}

#endif
