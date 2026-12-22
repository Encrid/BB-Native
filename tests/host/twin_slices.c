/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "cases.h"

static const char *const TEST_SLICES_PHASES[] = { "act", "walk" };

/*
** Loads a module whose system walk is of BRIDGE_RUN_SPLIT, with the split
** of the digit of the argument, on a pool of 4 threads, and runs one frame.
** The letter picks the module: w for the walk of the slices, s for the table
** of each thread, p for one global table. n is w on a build of the backend
** with no BACKEND_COPY, and f is w on a build whose instance_copy fails.
*/
void test_run_slices(host_t *h)
{
    bridge_artifact_t a;
    const char *path = h->arg[0] == 'w' || h->arg[0] == 'n'
        || h->arg[0] == 'f' ? TWIN_SLICES_PATH : h->arg[0] == 's' ? NSLICES_SELF_PATH
        : NSLICES_PLAIN_PATH;

    h->cfg.phases = TEST_SLICES_PHASES;
    h->cfg.phase_count = 2;
    h->cfg.threads = 4;
    if (h->arg[0] == 'n')
        h->backends[0].library = BRIDGE_NATIVE_NOCOPY_PATH;
    if (h->arg[0] == 'f')
        h->backends[0].library = BRIDGE_NATIVE_BADCOPY_PATH;
    if (host_open(h))
        return;
    host_state_native(&a, "game:slices@0.1.0", path);
    a.cfg.spawns = 16;
    a.cfg.split = (uint8_t)strtol(h->arg + 1, nullptr, 10);
    host_load(h, &a);
    test_run_phases(h, TEST_SLICES_PHASES, 2);
    host_close(h);
}
