/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "cases.h"

static const char *const TEST_LIST_PHASES[] = { "make", "look" };

static const char *const TEST_LIST_RUN[] = { "make", "look", "make", "look",
    "make", "look" };

/*
** Runs the module list of the twin with a heap of 4096 bytes and the probe
** of the argument, for a native module that writes the shared memory
** through its pointer. The twin hides the text of a failed check, and this
** host shows it.
*/
void test_run_list_raw(host_t *h)
{
    bridge_artifact_t a;
    bridge_setting_t probe = { .key = "probe", .kind = BRIDGE_INT,
        .v = { .i = strtol(h->arg, nullptr, 10) } };

    h->cfg.phases = TEST_LIST_PHASES;
    h->cfg.phase_count = 2;
    h->cfg.budget.heap = 4096;
    h->cfg.budget.sparse_sets = 4;
    if (host_open(h))
        return;
    host_state_native(&a, "game:list@0.1.0", TWIN_LIST_PATH);
    a.cfg.spawns = 16;
    a.cfg.settings = &probe;
    a.cfg.setting_count = 1;
    host_load(h, &a);
    test_run_phases(h, TEST_LIST_RUN, 6);
    host_close(h);
}

static const char *const TEST_CHECK_PHASES[] = { "poke" };

static const char *const TEST_CHECK_RUN[] = { "poke", "poke" };

static const char *const TEST_CHECK_READ[] = { "seen:Spot" };

/*
** Runs the module check of the twin with the probe of the argument, for the
** texts of the checks that only a native module names.
*/
void test_run_check_raw(host_t *h)
{
    bridge_artifact_t a;
    bridge_setting_t probe = { .key = "probe", .kind = BRIDGE_INT,
        .v = { .i = atoi(h->arg) } };

    h->cfg.phases = TEST_CHECK_PHASES;
    h->cfg.phase_count = 1;
    h->cfg.budget.sparse_sets = 1;
    h->cfg.budget.direct_indexed = 1;
    if (host_open(h))
        return;
    host_state_native(&a, "game:check@0.1.0", TWIN_CHECK_PATH);
    a.cfg.spawns = 8;
    a.cfg.persistent = 64;
    a.cfg.settings = &probe;
    a.cfg.setting_count = 1;
    a.cfg.read = TEST_CHECK_READ;
    a.cfg.read_count = 1;
    host_load(h, &a);
    test_run_phases(h, TEST_CHECK_RUN, 2);
    host_close(h);
}
