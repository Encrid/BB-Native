/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "native_inside.h"

#if defined(NATIVE_CUT_RUN_ON) && !defined(NATIVE_TEST_BUILD)
    #error NATIVE_CUT_* is for the test build of BB-Native only
#endif
#ifdef NATIVE_CUT_RUN_ON
constexpr bool NATIVE_RUN_ON = true;
#else
constexpr bool NATIVE_RUN_ON = false;
#endif

static const char *const NATIVE_CHECK_NAMES[] = { BRIDGE_CHECK_TEXTS };

static_assert(sizeof(NATIVE_CHECK_NAMES) / sizeof(NATIVE_CHECK_NAMES[0])
    == BRIDGE_NATIVE_CHECKS, "bridge_check.h has one text for each check");

void native_fail(const bridge_api_t *api, uint32_t check)
{
    backend_instance_t *i = native_get_instance(api);
    uint32_t none = 0;

    if (!check || check >= BRIDGE_NATIVE_CHECKS)
        check = BRIDGE_NATIVE_CHECKS;
    atomic_compare_exchange_strong(&i->failed, &none, check);
    if (i->calling == os_get_thread_id())
        NATIVE_JUMP(*i->jump);
    native_end_thread();
}

uint64_t native_refuse(backend_instance_t *i)
{
    i->refused = 1;
    if (NATIVE_RUN_ON)
        return (0);
    NATIVE_JUMP(*i->jump);
}

int native_tell_failed(backend_instance_t *i, uint32_t outer,
    backend_err_t *err)
{
    uint32_t check = atomic_exchange(&i->failed, outer);

    if (!check)
        return (0);
    snprintf(err->text, sizeof(err->text), "the module failed a check: %s",
        NATIVE_CHECK_NAMES[check % BRIDGE_NATIVE_CHECKS]);
    return (-1);
}
