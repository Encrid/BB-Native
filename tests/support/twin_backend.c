/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The adapter of the twin suite to BB-Native: the backend and its settings,
** the path of a module, and the text of a fault. The rest of the suite is the
** same bytes in BB-Wasm.
*/
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "twin_host.h"

static const char *const TWIN_PATHS[][2] = {
    { "twin", TWIN_PATH },
    { "twin-reach", TWIN_REACH_PATH },
    { "twin-check", TWIN_CHECK_PATH },
    { "twin-column", TWIN_COLUMN_PATH },
    { "twin-sort", TWIN_SORT_PATH },
    { "twin-walk", TWIN_WALK_PATH },
    { "twin-hold", TWIN_HOLD_PATH },
    { "twin-find", TWIN_FIND_PATH },
    { "twin-sched", TWIN_SCHED_PATH },
    { "twin-query", TWIN_QUERY_PATH },
    { "twin-ref", TWIN_REF_PATH },
    { "twin-clone", TWIN_CLONE_PATH },
    { "twin-edge", TWIN_EDGE_PATH },
    { "twin-edge-was", TWIN_EDGE_WAS_PATH },
    { "twin-edge-bee", TWIN_EDGE_BEE_PATH },
    { "twin-kept", TWIN_KEPT_PATH },
    { "twin-leave", TWIN_LEAVE_PATH },
    { "twin-list", TWIN_LIST_PATH },
    { "twin-post", TWIN_POST_PATH },
    { "twin-slices", TWIN_SLICES_PATH },
    { "twin-statics", TWIN_STATICS_PATH },
    { "twin-gen", TWIN_GEN_PATH },
    { "twin-gen-blind", TWIN_GEN_BLIND_PATH },
};

void twin_state(bridge_artifact_t *a, const char *identity, const char *name)
{
    constexpr size_t count = sizeof(TWIN_PATHS) / sizeof(*TWIN_PATHS);
    size_t k = 0;

    while (k < count && strcmp(TWIN_PATHS[k][0], name))
        k++;
    host_state_native(a, identity, k < count ? TWIN_PATHS[k][1] : name);
}

void twin_setup(twin_t *h)
{
    h->settings[0] = (bridge_setting_t){ "copies", BRIDGE_STRING, {},
        { .s = getenv("TEST_COPIES") } };
    h->backends[0] = (bridge_backend_t){ .name = "native",
        .library = BRIDGE_NATIVE_PATH, .settings = h->settings,
        .setting_count = 1 };
}

/* BB-Native cuts the row check in the module, so the backend stays. */
void twin_backend([[maybe_unused]] twin_t *h, [[maybe_unused]] bool cut)
{
}

const char *twin_fault(void)
{
    return ("the module failed a check: ");
}

void twin_free(void)
{
}
