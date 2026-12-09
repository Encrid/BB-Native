/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static void load_kinds(host_t *h, const char *identity, const char *path)
{
    bridge_artifact_t a;

    host_state_native(&a, identity, path);
    a.cfg.reloadable = BRIDGE_TRUE;
    a.cfg.hot_reload = BRIDGE_TRUE;
    host_load(h, &a);
}

static void reload_kinds(host_t *h, const char *path)
{
    bridge_artifact_t a;

    host_state_native(&a, "kind:one@0.2.0", path);
    a.cfg.reloadable = BRIDGE_TRUE;
    a.cfg.hot_reload = BRIDGE_TRUE;
    printf("reload: %d\n", bridge_reload(h->w, &a, 1));
}

static void load_world(host_t *h, const char *world)
{
    if (strncmp(world, "alone", 5))
        load_kinds(h, "kind:one@0.1.0", NKINDS_PATH);
    if (!strncmp(world, "two", 3))
        load_kinds(h, "kind:two@0.1.0", NKINDS_PATH);
    if (!strncmp(world, "other", 5))
        load_kinds(h, "other:two@0.1.0", NKINDS_OTHER_PATH);
}

static void change_world(host_t *h, const char *world)
{
    if (!strncmp(world, "two", 3) || !strncmp(world, "other", 5))
        printf("unload: %d\n", bridge_unload(h->w, "kind:one@0.1.0"));
    if (!strncmp(world, "reload", 6))
        reload_kinds(h, NKINDS_PATH);
    if (!strncmp(world, "wide", 4))
        reload_kinds(h, NKINDS_WIDE_PATH);
}

void test_describe(host_t *h)
{
    const char *path = strchr(h->arg, ' ');
    bridge_artifact_t a;

    if (!path || host_open(h))
        return;
    load_world(h, h->arg);
    host_state_native(&a, "look:look@0.1.0", path + 1);
    host_load(h, &a);
    host_run_frames_unsaid(h->w, 1);
    change_world(h, h->arg);
    host_run_frames_unsaid(h->w, 1);
    host_close(h);
}
