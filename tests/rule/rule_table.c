/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The build of the column copy from the header with
** no check of the table in bridge_native_get_column.
*/
#include CUT_TABLE
#include "rule.h"

static uint32_t check(const bridge_api_t *api, const bridge_native_column_t *s,
    bool store)
{
    uint32_t stride;

    if (setjmp(rule_fault.back))
        return (rule_fault.check);
    (void)bridge_native_column(api, s, store, &stride);
    return (0);
}

static void copy(const bridge_api_t *api, const bridge_native_column_t *s,
    bool store, void *bytes)
{
    if (store)
        bridge_native_column_set(api, s, bytes);
    else
        bridge_native_column_get(api, s, bytes);
}

const rule_build_t RULE_TABLE = { check, copy };
