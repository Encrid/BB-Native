/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "cases.h"

void test_run_split(host_t *h)
{
    if (host_open(h))
        return;
    test_load(h, "game:split@0.1.0", h->arg, 8);
    host_run_frames_unsaid(h->w, 1);
    host_close(h);
}

void test_run_unstarted(host_t *h)
{
    if (host_open(h))
        return;
    test_load(h, "game:unstarted@0.1.0", h->arg, 8);
    host_run_frames_unsaid(h->w, 1);
    host_close(h);
}

static const bridge_value_t TEST_TEXTS[2] = { { .s = "a" }, { .s = "bc" } };

static const bridge_value_t TEST_INTS[1] = { { .i = 4 } };

static const bridge_setting_list_t TEST_LISTS[3] = {
    { .item = BRIDGE_STRING, .count = 2, .items = TEST_TEXTS },
    { .item = BRIDGE_INT, .count = 1, .items = TEST_INTS },
    {}
};

static const bridge_setting_t TEST_PROBES[5][2] = {
    { { .key = "", .kind = BRIDGE_INT, .v = { .i = 9 } },
        { .key = "names", .kind = BRIDGE_LIST, .v = { .l = &TEST_LISTS[0] } } },
    {},
    { { .key = "ints", .kind = BRIDGE_LIST, .v = { .l = &TEST_LISTS[1] } } },
    { { .key = "empty", .kind = BRIDGE_LIST, .v = { .l = &TEST_LISTS[2] } } },
    { { .key = "name", .kind = BRIDGE_STRING, .v = { .s = "hello" } } },
};

static const uint32_t TEST_PROBE_COUNTS[5] = { 2, 0, 1, 1, 1 };

void test_run_probes(host_t *h)
{
    bridge_artifact_t a;
    int at = h->arg[0] - '0';

    h->cfg.budget.sparse_sets = 1;
    h->cfg.budget.direct_indexed = 1;
    if (host_open(h))
        return;
    host_state_native(&a, "game:probe@0.1.0",
        h->arg[1] == 'b' ? NREACH_BARE_PATH : NREACH_PATH);
    a.cfg.spawns = 8;
    a.cfg.persistent = 64;
    a.cfg.settings = TEST_PROBES[at];
    a.cfg.setting_count = TEST_PROBE_COUNTS[at];
    host_load(h, &a);
    host_run_frames_unsaid(h->w, 1);
    host_close(h);
}
