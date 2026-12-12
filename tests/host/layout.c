/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>

#include "cases.h"

static const char *const LAYOUTS[] = {
    NLAYOUT0_PATH, NLAYOUT1_PATH, NLAYOUT2_PATH, NLAYOUT3_PATH,
    NLAYOUT4_PATH, NLAYOUT5_PATH, NLAYOUT6_PATH, NLAYOUT7_PATH,
    NLAYOUT8_PATH, NLAYOUT9_PATH, NLAYOUT10_PATH, NLAYOUT11_PATH,
    NLAYOUT12_PATH, NLAYOUT13_PATH, NLAYOUT14_PATH
};

static const char *const TEST_LAYOUT_PHASES[] = { "spawn", "look" };

static void state_layout(bridge_artifact_t *a, const char *identity,
    const char *path)
{
    host_state_native(a, identity, path);
    a->cfg.spawns = 16;
    a->cfg.reloadable = BRIDGE_TRUE;
    a->cfg.hot_reload = BRIDGE_TRUE;
}

/*
** Loads the layout 0 and runs a frame, which spawns three entities of X.
** Then reloads with the layout that the argument names, and runs a frame,
** which reads X in that layout.
*/
void test_run_layout(host_t *h)
{
    long v = strtol(h->arg, nullptr, 10);
    bridge_artifact_t a;

    h->cfg.phases = TEST_LAYOUT_PHASES;
    h->cfg.phase_count = 2;
    if (v < 0 || v >= (long)(sizeof(LAYOUTS) / sizeof(*LAYOUTS))
        || host_open(h))
        return;
    state_layout(&a, "st:layout@0.1.0", LAYOUTS[0]);
    host_load(h, &a);
    test_run_phases(h, TEST_LAYOUT_PHASES, 2);
    state_layout(&a, "st:layout@0.2.0", LAYOUTS[v]);
    printf("reload %ld: %d\n", v, bridge_reload(h->w, &a, 1));
    test_run_phases(h, TEST_LAYOUT_PHASES, 2);
    host_close(h);
}
