/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_CASES_H
    #define TEST_CASES_H

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>

    #include "host.h"

typedef struct {
    const char *what;
    const char *path;
    int64_t sets;
    const char *phases[12];
} test_kept_case_t;

void test_hear(void *ud, const bridge_record_t *r);

void test_set(host_t *h);

void test_load(host_t *h, const char *identity, const char *path,
    int64_t spawns);

void test_load_watcher(host_t *h);

void test_run_phases(host_t *h, const char *const *phases, uint32_t count);

void test_run_mover(host_t *h);
void test_run_find(host_t *h);
void test_run_text(host_t *h);
void test_unload(host_t *h);
void test_run_cover(host_t *h);
void test_refuse_entry(host_t *h);
void test_enter_from_foreign_thread(host_t *h);
void test_observe(host_t *h);
void test_order_changes(host_t *h);
void test_run_order(host_t *h);
void test_state_limit(host_t *h);
void test_load_path(host_t *h);
void test_hand_setting(host_t *h);
void test_reload_builds(host_t *h);
void test_reload_side(host_t *h);
void test_clear_copies(host_t *h);
void test_run_imports(host_t *h);
void test_run_mover_alone(host_t *h);
void test_sweep_links(host_t *h);
void test_run_beside(host_t *h);

void test_run_beside_many(host_t *h);
void test_sweep(const char *call, unsigned at);
void test_read_kept(host_t *h);
void test_keep_bytes(host_t *h);
void test_load_no_init(host_t *h);
void test_load_keep(host_t *h);
void test_say(host_t *h);
void test_describe(host_t *h);
void test_run_layout(host_t *h);
void test_run_kept(host_t *h);
void test_run_slices(host_t *h);

void test_give_settings(host_t *h);

void test_run_twin(host_t *h);
void test_run_reach(host_t *h);
void test_run_split(host_t *h);
void test_run_unstarted(host_t *h);
void test_run_probes(host_t *h);
void test_run_check(host_t *h);
void test_run_column(host_t *h);
void test_run_sort(host_t *h);
void test_run_walk(host_t *h);
void test_run_lookup(host_t *h);
void test_run_sched(host_t *h);
void test_run_query(host_t *h);
void test_run_ref(host_t *h);
void test_run_list(host_t *h);
void test_run_post(host_t *h);
void test_run_leave(host_t *h);
void test_run_clone(host_t *h);
void test_run_edge(host_t *h);

#endif
