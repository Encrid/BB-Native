/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULE_H
    #define TEST_RULE_H

    #include <setjmp.h>

    #include "bridge_native_column.h"

/* The check that the last call failed, and the jump back from a failed call. */
typedef struct {
    jmp_buf back;
    uint32_t check;
} rule_fault_t;

/*
** One build of the header: its column check, and its copy. The check gives 0
** when the call passes, or the check that failed.
*/
typedef struct {
    uint32_t (*check)(const bridge_api_t *api,
        const bridge_native_column_t *s, bool store);
    void (*copy)(const bridge_api_t *api, const bridge_native_column_t *s,
        bool store, void *bytes);
} rule_build_t;

extern rule_fault_t rule_fault;
extern const rule_build_t RULE_WHOLE;
extern const rule_build_t RULE_WIDE;
extern const rule_build_t RULE_ORDER;
extern const rule_build_t RULE_KIND;
extern const rule_build_t RULE_STRIDE;
extern const rule_build_t RULE_COLUMN;
extern const rule_build_t RULE_FIELD;
extern const rule_build_t RULE_TABLE;
extern const rule_build_t RULE_ROW;

#endif
