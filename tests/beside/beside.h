/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_BESIDE_H
    #define TEST_BESIDE_H

    #include <stdint.h>

    #include "native_inside.h"

    #if defined(_WIN32)
        #define BESIDE_LIBRARY ".dll"
    #elif defined(__APPLE__)
        #define BESIDE_LIBRARY ".dylib"
    #else
        #define BESIDE_LIBRARY ".so"
    #endif

constexpr uint32_t BESIDE_SEEDS = 4'096;
constexpr uint32_t BESIDE_MOST = 48;
constexpr uint32_t BESIDE_IMPORTS = 12;
constexpr uint32_t BESIDE_NAME = 64;

enum beside_format { BESIDE_PE, BESIDE_ELF, BESIDE_MACHO, BESIDE_JUNK };

enum beside_reach {
    BESIDE_REACH_PE,
    BESIDE_REACH_ELF,
    BESIDE_REACH_MACHO,
    BESIDE_REACH_DEEP,
    BESIDE_REACH_CYCLE,
    BESIDE_REACH_MISSING,
    BESIDE_REACH_NOT_LIBRARY,
    BESIDE_REACH_JUNK_SIBLING,
    BESIDE_REACH_JUNK_MODULE,
    BESIDE_REACH_LEFT,
    BESIDE_REACH_DELAY,
    BESIDE_REACH_RPATH,
    BESIDE_REACH_KINDS
};

/*
** A folder beside a module: each library names the libraries it imports by
** their index, or by a name that is no file of the folder.
*/
typedef struct {
    uint32_t libraries;
    uint32_t others;
    enum beside_format format;
    enum beside_format formats[BESIDE_MOST + 1];
    uint32_t imports[BESIDE_MOST + 1][BESIDE_IMPORTS];
    uint32_t counts[BESIDE_MOST + 1];
    bool needed[BESIDE_MOST + 1];
    bool all;
} beside_world_t;

void beside_name(uint32_t k, uint32_t libraries, char *name, size_t size);
int beside_write(const char *path, enum beside_format format,
    char names[][BESIDE_NAME], uint32_t count, uint64_t seed);
void beside_cut_give_beside(const char *from, const char *skip,
    const char *folder);
void beside_shallow_give_beside(const char *from, const char *skip,
    const char *folder);

#endif
