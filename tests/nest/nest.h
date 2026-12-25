/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_NEST_H
    #define TEST_NEST_H

    #include "native_inside.h"

/* One build of the 8 files of src that keep and call the entries. */
typedef struct {
    const char *name;
    int (*define)(backend_instance_t *i, const backend_entry_t *entry,
        backend_err_t *err);
    int (*call)(backend_func_t *f, int32_t *status, backend_err_t *err);
    void (*fill)(bridge_api_t *api);
} nest_build_t;

extern const nest_build_t NEST_WHOLE;
extern const nest_build_t NEST_NESTED;
extern const nest_build_t NEST_RUN_ON;
extern const nest_build_t NEST_THREAD;
extern const nest_build_t NEST_UNSET;
extern const nest_build_t NEST_LAST;
extern const nest_build_t NEST_SPACE;
extern const nest_build_t NEST_CHECK;
extern const nest_build_t NEST_LATE;
extern const nest_build_t NEST_NAME;
extern const nest_build_t NEST_KNOWN;

enum nest_kind : uint32_t {
    NEST_ENTRY,
    NEST_REFUSE,
    NEST_INNER,
    NEST_FOREIGN,
    NEST_FAIL,
    NEST_FOREIGN_FAIL
};

typedef struct nest_script nest_script_t;

typedef struct {
    enum nest_kind kind;
    uint32_t entry;
    uint32_t check;
    bool unset;
    nest_script_t *inner;
} nest_step_t;

/* Calls entry k of the api, and gives what the module gets. */
uint64_t nest_call_entry(const bridge_api_t *api, uint32_t k);

/*
** Runs a step on a thread of its own, and waits for its end. Gives false when
** a failed check did not end the thread. *got takes the result of an entry.
*/
bool nest_on_thread(const bridge_api_t *api, const nest_step_t *step,
    uint64_t *got);

#endif
