/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/* The steps of the call rule that run on a thread of their own. */
#include "nest.h"

#ifdef _WIN32
    #include <process.h>
#endif

typedef struct {
    const bridge_api_t *api;
    const nest_step_t *step;
    uint64_t got;
    bool returned;
} nest_thread_t;

uint64_t nest_call_entry(const bridge_api_t *api, uint32_t k)
{
    switch (k) {
    case NATIVE_DECLARE: return (api->declare(api, 0));
    case NATIVE_ADD_SYSTEM: return (api->add_system(api, 0));
    case NATIVE_OBSERVE: return (api->observe(api, 0));
    case NATIVE_SPAWN: return (api->spawn(api));
    case NATIVE_DESTROY: api->destroy(api, 1); return (0);
    case NATIVE_ATTACH: api->attach(api, 1, 0, 0); return (0);
    case NATIVE_DETACH: api->detach(api, 1, 0); return (0);
    case NATIVE_ALLOC: return (api->alloc(api, 8));
    case NATIVE_DESCRIBE: return (api->describe(api, 0));
    case NATIVE_FIND: return (api->find(api, 0));
    case NATIVE_QUEUED: return (api->queued(api, 0, 0));
    case NATIVE_HOLDERS: return (api->holders(api, 0));
    case NATIVE_CLONE: return (api->clone(api, 0));
    case NATIVE_RESIZE: api->resize(api, 0); return (0);
    default: api->send(api, 0, 0); return (0);
    }
}

#ifdef _WIN32
static unsigned __stdcall nest_away(void *p)
#else
static void *nest_away(void *p)
#endif
{
    nest_thread_t *t = p;

    if (t->step->kind == NEST_FOREIGN_FAIL && !t->step->unset)
        t->api->fail(t->api, t->step->check);
    else
        t->got = nest_call_entry(t->api, t->step->entry);
    t->returned = true;
    return (0);
}

bool nest_on_thread(const bridge_api_t *api, const nest_step_t *step,
    uint64_t *got)
{
    nest_thread_t t = { api, step, 0, false };

#ifdef _WIN32
    HANDLE h = (HANDLE)_beginthreadex(nullptr, 0, nest_away, &t, 0, nullptr);

    if (!h)
        return (false);
    WaitForSingleObject(h, INFINITE);
    CloseHandle(h);
#else
    pthread_t h;

    if (pthread_create(&h, nullptr, nest_away, &t))
        return (false);
    pthread_join(h, nullptr);
#endif
    *got = t.got;
    return (t.returned == (step->kind != NEST_FOREIGN_FAIL));
}
