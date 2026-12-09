/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "cases.h"

static const bridge_value_t TEST_TYPES[2] = { { .s = "kind:body_t" },
    { .s = "kind:team_t" } };

static const bridge_setting_list_t TEST_LIST = { .item = BRIDGE_STRING,
    .count = 2, .items = TEST_TYPES };

static const bridge_setting_t TEST_GIVEN[6] = {
    { .key = "types", .kind = BRIDGE_LIST, .v = { .l = &TEST_LIST } },
    { .key = "count", .kind = BRIDGE_INT, .v = { .i = -7 } },
    { .key = "ratio", .kind = BRIDGE_FLOAT, .v = { .f = 0.25 } },
    { .key = "on", .kind = BRIDGE_BOOL, .v = { .b = true } },
    { .key = "name", .kind = BRIDGE_STRING, .v = { .s = "hello" } },
    { .key = "", .kind = BRIDGE_INT, .v = { .i = 9 } }
};

void test_give_settings(host_t *h)
{
    bridge_artifact_t a;

    if (host_open(h))
        return;
    host_state_native(&a, "give:given@0.1.0", NGIVEN_PATH);
    if (!strcmp(h->arg, "every")) {
        a.cfg.settings = TEST_GIVEN;
        a.cfg.setting_count = 6;
    }
    host_load(h, &a);
    host_run_frames_unsaid(h->w, 1);
    host_close(h);
}
