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
constexpr uint32_t BESIDE_MANY = 260;

enum beside_format { BESIDE_PE, BESIDE_ELF, BESIDE_MACHO, BESIDE_JUNK };

/*
** A damage of a written file: a cut at a length, more names than the reader
** keeps, or 1 field of a format changed. Each is in beside_write.c.
*/
enum beside_damage {
    BESIDE_WHOLE,
    BESIDE_CUT,
    BESIDE_LONG,
    BESIDE_WIDE,
    BESIDE_NO_SIGN,
    BESIDE_PE32,
    BESIDE_OLD_DELAY,
    BESIDE_FAR_TABLE,
    BESIDE_FAR_NAME,
    BESIDE_NO_DIRS,
    BESIDE_FEW_DIRS,
    BESIDE_NO_VSIZE,
    BESIDE_BIG_VSIZE,
    BESIDE_FAR_EXPORT,
    BESIDE_DOTTED,
    BESIDE_HIGH_BYTE,
    BESIDE_FLOOD,
    BESIDE_SECTIONS,
    BESIDE_NO_FUNCTIONS,
    BESIDE_FAR_FUNCTIONS,
    BESIDE_FAR_FORWARD,
    BESIDE_LONG_FORWARD,
    BESIDE_PATH_FORWARD,
    BESIDE_HIGH_FORWARD,
    BESIDE_PART_FORWARD,
    BESIDE_LONG_BARE,
    BESIDE_END_TABLE,
    BESIDE_ELF32,
    BESIDE_BIG,
    BESIDE_SMALL_HEAD,
    BESIDE_STATIC,
    BESIDE_NO_NULL,
    BESIDE_NO_STRTAB,
    BESIDE_LOW_STRTAB,
    BESIDE_HIGH_STRTAB,
    BESIDE_FAR_SEGMENT,
    BESIDE_SMALL_CMD,
    BESIDE_LOW_NAME,
    BESIDE_HIGH_NAME,
    BESIDE_DIR_NAME
};

typedef struct {
    enum beside_format format;
    char (*names)[BESIDE_NAME];
    uint32_t count;
    uint64_t seed;
    enum beside_damage damage;
    size_t cut;
} beside_file_t;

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
    BESIDE_REACH_SUFFIX,
    BESIDE_REACH_FORWARD,
    BESIDE_REACH_BARE,
    BESIDE_REACH_LINK,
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
    uint64_t seed;
} beside_world_t;

typedef void (*beside_give_t)(const char *from, const char *skip,
    const char *folder);

extern size_t beside_end;

int beside_write(const char *path, enum beside_format format,
    char names[][BESIDE_NAME], uint32_t count, uint64_t seed);
int beside_way(const char *name, uint64_t seed, uint32_t k);
int beside_put(const char *path, const beside_file_t *file);
const char *beside_check(const beside_world_t *w, const char *copy, char *bad,
    size_t size);
int beside_damaged(beside_give_t give, const char *base);
void beside_cut_give_beside(const char *from, const char *skip,
    const char *folder);
void beside_shallow_give_beside(const char *from, const char *skip,
    const char *folder);
void beside_cased_give_beside(const char *from, const char *skip,
    const char *folder);
void beside_forward_give_beside(const char *from, const char *skip,
    const char *folder);
void beside_bare_give_beside(const char *from, const char *skip,
    const char *folder);
void beside_link_give_beside(const char *from, const char *skip,
    const char *folder);

#endif
