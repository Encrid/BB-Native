/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_SAY_RULE_H
    #define TEST_SAY_RULE_H

    #include <wchar.h>

    #include "bridge_native_api.h"

/*
** One build of bridge_native_log.h: a line from a format and 3 values, a line
** from a wide text (which can make vsnprintf fail), and a line of bytes.
*/
typedef struct {
    const char *name;
    void (*say)(const bridge_api_t *api, uint32_t level, const char *format,
        const char *s, uint32_t u, int d);
    void (*wide)(const bridge_api_t *api, uint32_t level, const wchar_t *w);
    void (*log)(const bridge_api_t *api, uint32_t level, const char *text,
        uint32_t len, uint32_t a0, uint32_t a1);
} say_build_t;

extern const say_build_t SAY_WHOLE;
extern const say_build_t SAY_LEVEL;
extern const say_build_t SAY_FULL;
extern const say_build_t SAY_ERROR;
extern const say_build_t SAY_ROOM;
extern const say_build_t SAY_ALIGN;
extern const say_build_t SAY_CLAMP;
extern const say_build_t SAY_USED;
extern const say_build_t SAY_A0;
extern const say_build_t SAY_SYSTEM;
extern const say_build_t SAY_A1;
extern const say_build_t SAY_LENGTH;
extern const say_build_t SAY_KEEP;

#endif
