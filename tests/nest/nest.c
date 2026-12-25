/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The call rule of src/native_func.c, src/native_check.c and native_enter of
** src/native_inside.h. For each seed of the file {seeds}, 1 instance gets a
** seeded part of the 15 entries, then runs NEST_CALLS seeded invocations. A
** step calls an entry from the thread of the call or from another thread,
** calls an entry that refuses, calls an entry whose host makes a call of the
** same instance from inside it, or fails a check on either thread. The rule:
** - define_func keeps each name of the table in the namespace of Bridge, and
**   refuses each other name and namespace by name.
** - A set entry runs and gives its result to the thread of the call. On
**   another thread it gives 0 and does not run.
** - An unset entry gives 0, or fails its own check where it has one.
** - An entry that refuses ends its call at once. The status stays as the
**   caller set it, and the call gives 0.
** - A failed check ends its call at once, or ends the other thread. The call
**   gives -1 and the text of the first check that failed in it.
** - An entry called when no call runs gives 0 and does not run.
** - A call from inside a call keeps its own refusal and its own check.
** The first fault of a seed prints "seed <n>: ". A row gives a build of
** nest.h. The rule must hold for whole, and fail for each cut.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "nest.h"
#include "rows.h"
#include "seeds.h"

constexpr uint32_t NEST_CALLS = 8;
constexpr uint32_t NEST_STEPS = 8;
constexpr uint32_t NEST_DEPTH = 3;
constexpr uint32_t NEST_POOL = 1 + NEST_STEPS + NEST_STEPS * NEST_STEPS;

/* An entry: its name, its check when it is unset, and if it gives a result. */
typedef struct {
    const char *name;
    uint32_t check;
    bool gives;
} nest_entry_t;

static const nest_entry_t NEST_ENTRIES[NATIVE_ENTRIES] = {
    { "declare", 0, true }, { "add_system", 0, true },
    { "observe", 0, true }, { "spawn", 0, true }, { "destroy", 0, false },
    { "attach", 0, false }, { "detach", 0, false }, { "alloc", 0, true },
    { "describe", 0, true }, { "find", BRIDGE_NATIVE_CHECK_FIND, true },
    { "queued", BRIDGE_NATIVE_CHECK_QUEUED, true },
    { "holders", BRIDGE_NATIVE_CHECK_HOLDERS, true },
    { "clone", BRIDGE_NATIVE_CHECK_CLONE, true },
    { "resize", BRIDGE_NATIVE_CHECK_RESIZE, false },
    { "send", BRIDGE_NATIVE_CHECK_SEND, false }
};

static const char *const NEST_TEXTS[] = { BRIDGE_CHECK_TEXTS };

static const nest_build_t *const NEST_BUILDS[] = {
    &NEST_WHOLE, &NEST_NESTED, &NEST_RUN_ON, &NEST_THREAD, &NEST_UNSET,
    &NEST_LAST, &NEST_SPACE, &NEST_CHECK, &NEST_LATE, &NEST_NAME,
    &NEST_KNOWN
};

constexpr uint32_t NEST_BUILD_COUNT = sizeof(NEST_BUILDS)
    / sizeof(NEST_BUILDS[0]);

struct nest_script {
    nest_step_t steps[NEST_STEPS];
    uint32_t count;
};

/* The kinds of input that the rule must reach over the seeds. */
enum {
    REACH_ENTRY,
    REACH_REFUSE,
    REACH_AFTER_REFUSE,
    REACH_AFTER_INNER,
    REACH_DEEP,
    REACH_UNSET,
    REACH_FOREIGN,
    REACH_FAIL,
    REACH_FOREIGN_FAIL,
    REACH_SECOND,
    REACH_UNKNOWN,
    REACH_FOREIGN_UNSET,
    REACH_LATE,
    REACH_KINDS
};

static const char *const REACH_NAMES[REACH_KINDS] = {
    "an entry that runs", "an entry that refuses",
    "a refusal before the last step of its call",
    "an entry of a call after a refusal in a call inside it",
    "a refusal at depth 3, then an entry at depth 2 and one at depth 1",
    "an unset entry that gives 0", "a set entry from another thread",
    "a failed check", "a check failed on another thread",
    "a second check that fails in 1 call", "a check that has no name",
    "an unset entry with a check from another thread",
    "a set entry called when no call runs"
};

/* One call that runs: its script, the place of its step, and its checks. */
typedef struct {
    const nest_script_t *script;
    uint32_t at;
    uint32_t failed;
    bool ends;
    bool refuses;
} nest_level_t;

typedef struct {
    uint64_t state;
    uint64_t seed;
    uint32_t input;
    uint32_t faults;
    uint32_t ran;
    uint32_t reach[REACH_KINDS];
    uint32_t unset[NATIVE_ENTRIES];
    bool set[NATIVE_ENTRIES];
    const nest_step_t *step;
    const nest_build_t *build;
    backend_instance_t *i;
    nest_script_t pool[NEST_POOL];
    uint32_t used;
    nest_level_t levels[NEST_DEPTH + 1];
    uint32_t depth;
    bool inner_refused;
    uint32_t deep;
} nest_t;

static nest_t n;
static seeds_t seeds;

static uint32_t nest_below(uint32_t count)
{
    uint64_t z = (n.state += 0x9E37'79B9'7F4A'7C15u);

    z = (z ^ (z >> 30)) * 0xBF58'476D'1CE4'E5B9u;
    z = (z ^ (z >> 27)) * 0x94D0'49BB'1331'11EBu;
    return ((uint32_t)((z ^ (z >> 31)) % count));
}

static void nest_fault(const char *what)
{
    if (!n.faults)
        printf("seed %llu: input %u: %s\n", (unsigned long long)n.seed,
            n.input, what);
    n.faults++;
}

static void nest_run(const nest_script_t *s);

/* The host of entry k: it gives 1000 + k, refuses, or makes a call inside. */
static int nest_host(void *ud, const uint64_t *args, uint64_t *result)
{
    uint32_t k = (uint32_t)(uintptr_t)ud;
    const nest_step_t *step = n.step;

    (void)args;
    n.ran++;
    if (!step || step->entry != k)
        return (nest_fault(n.depth ? "an entry ran that its step does not run"
            : "an entry ran after its call returned"), 0);
    if (step->kind == NEST_REFUSE)
        return (1);
    if (step->kind == NEST_INNER) {
        uint32_t ran = n.ran;

        nest_run(step->inner);
        n.ran = ran;
        n.step = step;
    }
    *result = 1000 + k;
    return (0);
}

/* The model of a check that fails in a call: the first one stays. */
static void nest_model_fail(nest_level_t *l, uint32_t check)
{
    bool known = check && check < BRIDGE_NATIVE_CHECKS;

    n.reach[REACH_SECOND] += l->failed != 0;
    n.reach[REACH_UNKNOWN] += !known;
    if (!l->failed)
        l->failed = known ? check : BRIDGE_NATIVE_CHECKS;
}

/* A step on another thread: no entry runs, and a failed check ends it. */
static void nest_foreign(const bridge_api_t *api, nest_level_t *l,
    nest_step_t step)
{
    uint32_t ran = n.ran;
    uint32_t check = NEST_ENTRIES[step.entry].check;
    uint64_t got = 0;

    n.step = nullptr;
    if (step.kind == NEST_FOREIGN && !n.set[step.entry] && check) {
        step.kind = NEST_FOREIGN_FAIL;
        step.check = check;
        step.unset = true;
        n.reach[REACH_FOREIGN_UNSET]++;
        n.unset[step.entry]++;
    }
    n.reach[REACH_FOREIGN] += step.kind == NEST_FOREIGN && n.set[step.entry];
    n.reach[REACH_FOREIGN_FAIL] += step.kind == NEST_FOREIGN_FAIL;
    if (step.kind == NEST_FOREIGN_FAIL)
        nest_model_fail(l, step.check);
    if (!nest_on_thread(api, &step, &got))
        nest_fault("a thread did not end as its step ends it");
    if (got || n.ran != ran)
        nest_fault("an entry ran for another thread");
}

/* Counts the inputs that follow a refusal in a call inside this one. */
static void nest_reach_after(uint32_t level)
{
    n.reach[REACH_AFTER_INNER] += n.inner_refused;
    n.inner_refused = false;
    if (level == 2 && n.deep == 1)
        n.deep = 2;
    n.reach[REACH_DEEP] += level == 1 && n.deep == 2;
    n.deep = level == 1 ? 0 : n.deep;
}

/* A step on the thread of the call. */
static void nest_step(const bridge_api_t *api, nest_level_t *l,
    const nest_step_t *step)
{
    const nest_entry_t *e = &NEST_ENTRIES[step->entry];
    bool set = n.set[step->entry];
    uint32_t ran = n.ran;
    uint64_t got;

    if (step->kind == NEST_FAIL || (!set && e->check)) {
        n.reach[REACH_FAIL] += step->kind == NEST_FAIL;
        n.unset[step->entry] += step->kind != NEST_FAIL;
        nest_model_fail(l, step->kind == NEST_FAIL ? step->check : e->check);
        l->ends = true;
    }
    l->refuses = set && step->kind == NEST_REFUSE;
    n.reach[REACH_UNSET] += !l->ends && !set;
    n.reach[REACH_ENTRY] += !l->ends && set && !l->refuses;
    n.step = set ? step : nullptr;
    if (step->kind == NEST_FAIL)
        api->fail(api, step->check);
    got = nest_call_entry(api, step->entry);
    n.step = nullptr;
    if (l->ends)
        nest_fault("a call went on after a check of it failed");
    if (l->refuses)
        nest_fault("a call went on after an entry of it refused");
    if (set && n.ran != ran + 1u)
        nest_fault("an entry of a call that did not refuse did not run");
    if (got != (set && e->gives ? 1000u + step->entry : 0))
        nest_fault(set ? "an entry gave another result than its host"
            : "an unset entry gave a result");
}

/* The module: it runs the steps of its level, and checks each one. */
static int nest_module(const bridge_api_t *api)
{
    nest_level_t *l = &n.levels[n.depth];

    for (l->at = 0; l->at < l->script->count; l->at++) {
        const nest_step_t *step = &l->script->steps[l->at];

        nest_reach_after(n.depth);
        if (step->kind == NEST_FOREIGN || step->kind == NEST_FOREIGN_FAIL)
            nest_foreign(api, l, *step);
        else
            nest_step(api, l, step);
    }
    return (5);
}

/* Checks what a call gave against the model of its level. */
static void nest_judge(const nest_level_t *l, int got, int32_t status,
    const backend_err_t *err)
{
    char want[sizeof(err->text)] = "";
    bool ended = l->ends || l->refuses;

    if (l->failed)
        snprintf(want, sizeof(want), "the module failed a check: %s",
            NEST_TEXTS[l->failed % BRIDGE_NATIVE_CHECKS]);
    if (got != (l->failed ? -1 : 0))
        nest_fault(l->failed ? "a call with a failed check gave 0"
            : "a call with no failed check failed");
    if (strcmp(err->text, want))
        nest_fault("a call gave another text than its first failed check");
    if (status != (ended ? -7 : 5))
        nest_fault(ended ? "a call that ended early gave a status"
            : "a call gave another status than its module");
}

/* Runs a script as a call of the instance, 1 level deeper. */
static void nest_run(const nest_script_t *s)
{
    backend_func_t f = { n.i, nest_module, nullptr };
    backend_err_t err = {};
    int32_t status = -7;
    uint32_t level = ++n.depth;
    nest_level_t *l = &n.levels[level];
    int got;

    *l = (nest_level_t){ .script = s };
    got = n.build->call(&f, &status, &err);
    n.step = nullptr;
    n.depth--;
    nest_judge(l, got, status, &err);
    n.reach[REACH_REFUSE] += l->refuses;
    n.reach[REACH_AFTER_REFUSE] += l->refuses && l->at + 1 < s->count;
    n.inner_refused = level > 1 && l->refuses;
    if (level == NEST_DEPTH && l->refuses)
        n.deep = 1;
}

static enum nest_kind nest_kind_of(uint32_t r, bool deepest)
{
    if (r < 40)
        return (NEST_ENTRY);
    if (r < 52)
        return (NEST_REFUSE);
    if (r < 78)
        return (deepest ? NEST_ENTRY : NEST_INNER);
    if (r < 92)
        return (r < 88 ? NEST_FAIL : NEST_FOREIGN);
    return (r < 96 ? NEST_FOREIGN_FAIL : NEST_ENTRY);
}

/* Makes a script of 1 to NEST_STEPS steps, with calls inside down to depth. */
static nest_script_t *nest_make(uint32_t depth)
{
    nest_script_t *s = &n.pool[n.used++];

    s->count = 1 + nest_below(NEST_STEPS);
    for (uint32_t k = 0; k < s->count; k++) {
        nest_step_t *step = &s->steps[k];

        step->kind = nest_kind_of(nest_below(100), depth >= NEST_DEPTH);
        step->entry = nest_below(NATIVE_ENTRIES);
        step->check = nest_below(BRIDGE_NATIVE_CHECKS + 4);
        step->unset = false;
        step->inner = nullptr;
        if (step->kind == NEST_INNER)
            step->inner = nest_make(depth + 1);
    }
    return (s);
}

/* Calls a set entry when no call runs: it gives 0 and does not run. */
static void nest_late(void)
{
    uint32_t k = nest_below(NATIVE_ENTRIES);
    uint32_t ran = n.ran;

    if (!n.set[k])
        return;
    n.reach[REACH_LATE]++;
    if (nest_call_entry(&n.i->api, k) || n.ran != ran)
        nest_fault("an entry gave a result after its call returned");
}

/* Gives define_func a name or a namespace that is not of the table. */
static void nest_define_wrong(bool space)
{
    const char *name = NEST_ENTRIES[nest_below(NATIVE_ENTRIES)].name;
    char wrong[32];
    char want[128];
    backend_err_t err = {};
    backend_entry_t e = { space ? "other" : BRIDGE_NAMESPACE, wrong,
        nest_host, nullptr, nullptr };

    snprintf(wrong, sizeof(wrong), "%s%s", name, space ? "" : "_");
    snprintf(want, sizeof(want), "the native SDK has no entry '%s'", wrong);
    if (n.build->define(n.i, &e, &err) != -1 || strcmp(err.text, want))
        nest_fault(space ? "define_func kept an entry of another namespace"
            : "define_func kept a name that is not in the table");
}

/* Sets a seeded part of the entries, about 7 of 8. */
static void nest_define(void)
{
    backend_err_t err = {};

    for (uint32_t k = 0; k < NATIVE_ENTRIES; k++) {
        backend_entry_t e = { BRIDGE_NAMESPACE, NEST_ENTRIES[k].name,
            nest_host, (void *)(uintptr_t)k, nullptr };

        n.set[k] = nest_below(8) != 0;
        if (n.set[k] && n.build->define(n.i, &e, &err))
            nest_fault("define_func refused an entry of the table");
    }
    nest_define_wrong(false);
    nest_define_wrong(true);
}

/* Runs the seeds on 1 instance each, and gives the count of seeds that hold. */
static uint32_t nest_seeds_held(void)
{
    uint32_t held = 0;

    for (uint32_t s = 0; s < seeds.count; s++) {
        n.i = calloc(1, sizeof(*n.i));
        if (!n.i)
            return (printf("FAIL: no memory for an instance\n"), 0);
        n.seed = seeds.at[s];
        n.state = n.seed;
        n.faults = 0;
        n.input = 0;
        n.build->fill(&n.i->api);
        nest_define();
        for (; n.input < NEST_CALLS && !n.faults; n.input++) {
            n.used = 0;
            n.deep = 0;
            nest_run(nest_make(1));
            nest_late();
        }
        free(n.i);
        held += !n.faults;
    }
    return (held);
}

/* Tells each kind of input that no seed reached, and gives their count. */
static uint32_t nest_missed(void)
{
    uint32_t missed = 0;

    for (uint32_t k = 0; k < REACH_KINDS; k++)
        if (!n.reach[k]) {
            printf("the call rule reached no input of %s\n", REACH_NAMES[k]);
            missed++;
        }
    for (uint32_t k = 0; k < NATIVE_ENTRIES; k++)
        if (NEST_ENTRIES[k].check && !n.unset[k]) {
            printf("the call rule did not reach %s unset\n",
                NEST_ENTRIES[k].name);
            missed++;
        }
    if (!missed)
        printf("the call rule reached each kind of input\n");
    return (missed);
}

static int run(int argc, char **argv)
{
    uint32_t held;
    uint32_t k = 0;

    while (argc > 1 && k < NEST_BUILD_COUNT
        && strcmp(argv[1], NEST_BUILDS[k]->name))
        k++;
    if (argc < 2 || k == NEST_BUILD_COUNT)
        return (printf("FAIL: give the name of a build\n"), 1);
    memset(&n, 0, sizeof(n));
    n.build = NEST_BUILDS[k];
    held = nest_seeds_held();
    held = nest_missed() && !k ? 0 : held;
    printf("the call rule %s for the %s build: %u seeds hold of %u\n",
        held == seeds.count ? "held" : "failed", argv[1], held, seeds.count);
    return (held == seeds.count ? 0 : 1);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc < 2 || !seeds_read(&seeds, argv[1]))
        return (printf("FAIL: give the file of the seeds, then a build or "
            "none\n"), 1);
    return (argc > 2 ? run(argc - 1, argv + 1) : rows_run(run));
}
