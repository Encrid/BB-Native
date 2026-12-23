/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The nest rule of call in src/native_func.c. For each seed of the file
** {seeds}, NEST_CALLS invocations of a generated script on 1 instance. A step
** calls an entry, calls an entry that refuses, or calls an entry whose host
** makes a call of the same instance from inside it, with its own script.
** The rule follows native_enter of src/native_inside.h: an entry runs and
** gives its result, and an entry that refuses ends its invocation at once.
** The module then runs no more step, call gives 0, and the status stays as
** the caller set it. A call made from inside a call keeps its own refusal:
** the call around it sees the refusal end the inner call, and its own later
** entries still run and give their results. A failed step prints
** "seed <n>: ".
**
** A row gives a build: whole runs call of src/native_func.c, and cut runs
** nest_cut.c, the copy of src/native_func.c without the line that gives back
** the refusal of the call around a call. The rule must fail for cut.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "nest.h"
#include "rows.h"

constexpr uint32_t NEST_CALLS = 32;
constexpr uint32_t NEST_STEPS = 8;
constexpr uint32_t NEST_DEPTH = 3;
constexpr uint32_t NEST_SEEDS = 4'096;
constexpr uint32_t NEST_POOL = 1 + NEST_STEPS + NEST_STEPS * NEST_STEPS;

/* The names of the entries, as NATIVE_ENTRY_NAMES of src/native_func.c. */
static const char *const NEST_NAMES[NATIVE_ENTRIES] = {
    "declare", "add_system", "observe", "spawn", "destroy", "attach",
    "detach", "alloc", "describe", "find", "queued", "holders", "clone",
    "resize", "send"
};

/* The 4 entries that the rule calls, and the result of each host. */
static const uint32_t NEST_ENTRIES[4] = {
    NATIVE_DECLARE, NATIVE_SPAWN, NATIVE_ALLOC, NATIVE_DESCRIBE
};

enum nest_kind : uint32_t {
    NEST_ENTRY,
    NEST_REFUSE,
    NEST_INNER
};

typedef struct nest_script nest_script_t;

typedef struct {
    enum nest_kind kind;
    uint32_t entry;
    nest_script_t *inner;
} nest_step_t;

struct nest_script {
    nest_step_t steps[NEST_STEPS];
    uint32_t count;
};

/* The kinds of step that the rule must reach over the seeds. */
enum {
    REACH_ENTRY,
    REACH_REFUSE,
    REACH_AFTER_REFUSE,
    REACH_INNER,
    REACH_AFTER_INNER_REFUSE,
    REACH_DEEP,
    REACH_KINDS
};

static const char *const REACH_NAMES[REACH_KINDS] = {
    "an entry that runs", "an entry that refuses",
    "a refusal before the last step of its call",
    "a call from inside a call",
    "an entry of a call after a refusal in a call inside it",
    "a refusal at depth 3, then an entry at depth 2 and one at depth 1"
};

typedef struct {
    uint64_t state;
    uint64_t seed;
    uint32_t input;
    uint32_t faults;
    uint32_t ran;
    uint32_t reach[REACH_KINDS];
    const nest_step_t *step;
    backend_instance_t *i;
    nest_call_t call;
    nest_script_t pool[NEST_POOL];
    uint32_t used;
    const nest_script_t *running[NEST_DEPTH + 1];
    uint32_t depth;
    uint32_t reached[NEST_DEPTH + 1];
    bool inner_refused;
    uint32_t deep;
} nest_t;

static nest_t n;
static uint64_t nest_seeds[NEST_SEEDS];
static uint32_t nest_seed_count;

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

/* Calls entry k of the api, and gives what the module gets. */
static uint64_t nest_call_entry(const bridge_api_t *api, uint32_t k)
{
    if (k == NATIVE_DECLARE)
        return (api->declare(api, 0));
    if (k == NATIVE_SPAWN)
        return (api->spawn(api));
    if (k == NATIVE_ALLOC)
        return (api->alloc(api, 8));
    return (api->describe(api, 0));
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
        return (nest_fault("an entry ran that the step did not call"), 0);
    if (step->kind == NEST_REFUSE)
        return (1);
    if (step->kind == NEST_INNER) {
        uint32_t ran = n.ran;

        n.reach[REACH_INNER]++;
        nest_run(step->inner);
        n.ran = ran;
        n.step = step;
    }
    *result = 1000 + k;
    return (0);
}

/* The module: it runs the steps of its level, and checks each one. */
static int nest_module(const bridge_api_t *api)
{
    uint32_t level = n.depth;
    const nest_script_t *s = n.running[level];

    for (uint32_t k = 0; k < s->count; k++) {
        const nest_step_t *step = &s->steps[k];
        uint32_t ran = n.ran;
        uint64_t got;

        n.reached[level] = k;
        n.reach[REACH_ENTRY] += step->kind == NEST_ENTRY;
        n.reach[REACH_AFTER_INNER_REFUSE] += n.inner_refused;
        n.inner_refused = false;
        if (level == 2 && n.deep == 1)
            n.deep = 2;
        n.reach[REACH_DEEP] += level == 1 && n.deep == 2;
        n.deep = level == 1 ? 0 : n.deep;
        n.step = step;
        got = nest_call_entry(api, step->entry);
        n.step = nullptr;
        if (step->kind == NEST_REFUSE)
            nest_fault("a call went on after an entry of it refused");
        if (n.ran != ran + 1u)
            nest_fault("an entry of a call that did not refuse did not run");
        if (got != 1000u + step->entry)
            nest_fault("an entry gave another result than its host");
    }
    return (5);
}

/* The place of the first refusal of a script, or its count if none. */
static uint32_t nest_first_refusal(const nest_script_t *s)
{
    uint32_t k = 0;

    while (k < s->count && s->steps[k].kind != NEST_REFUSE)
        k++;
    return (k);
}

/* Runs a script as a call of the instance, 1 level deeper. */
static void nest_run(const nest_script_t *s)
{
    backend_func_t f = { n.i, nest_module, nullptr };
    backend_err_t err = {};
    int32_t status = -7;
    uint32_t level = ++n.depth;
    uint32_t at = nest_first_refusal(s);
    bool refuses = at < s->count;
    int got;

    n.running[level] = s;
    n.reached[level] = UINT32_MAX;
    got = n.call(&f, &status, &err);
    n.step = nullptr;
    n.depth--;
    n.reach[REACH_REFUSE] += refuses;
    n.reach[REACH_AFTER_REFUSE] += refuses && at + 1 < s->count;
    n.inner_refused = level > 1 && refuses;
    if (level == 3 && refuses)
        n.deep = 1;
    if (got)
        nest_fault("a call gave a failed check");
    if (status != (refuses ? -7 : 5))
        nest_fault(refuses ? "a call that a refusal ended gave a status"
            : "a call gave another status than its module");
    if (refuses && n.reached[level] != at)
        nest_fault("a refusal did not end its call at its own step");
}

/* Makes a script of 1 to NEST_STEPS steps, with calls inside down to depth. */
static nest_script_t *nest_make(uint32_t depth)
{
    nest_script_t *s = &n.pool[n.used++];

    s->count = 1 + nest_below(NEST_STEPS);
    for (uint32_t k = 0; k < s->count; k++) {
        nest_step_t *step = &s->steps[k];
        uint32_t r = nest_below(10);

        step->entry = NEST_ENTRIES[nest_below(4)];
        step->kind = r < 5 ? NEST_ENTRY : r < 7 ? NEST_REFUSE : NEST_INNER;
        step->inner = nullptr;
        if (step->kind == NEST_INNER && depth >= NEST_DEPTH)
            step->kind = NEST_ENTRY;
        if (step->kind == NEST_INNER)
            step->inner = nest_make(depth + 1);
    }
    return (s);
}

/* Runs the seeds on 1 instance each, and gives the count of seeds that hold. */
static uint32_t nest_seeds_held(void)
{
    uint32_t held = 0;
    backend_err_t err = {};

    for (uint32_t s = 0; s < nest_seed_count; s++) {
        backend_instance_t *i = calloc(1, sizeof(*i));

        if (!i)
            return (printf("FAIL: no memory for an instance\n"), 0);
        n.seed = nest_seeds[s];
        n.state = n.seed;
        n.faults = 0;
        n.i = i;
        native_fill_api(&i->api);
        for (uint32_t k = 0; k < NATIVE_ENTRIES; k++) {
            backend_entry_t e = { BRIDGE_NAMESPACE, NEST_NAMES[k],
                nest_host, (void *)(uintptr_t)k, nullptr };

            if (define_func(i, &e, &err))
                nest_fault("define_func refused an entry of the table");
        }
        for (n.input = 0; n.input < NEST_CALLS && !n.faults; n.input++) {
            n.used = 0;
            n.deep = 0;
            nest_run(nest_make(1));
        }
        free(i);
        held += !n.faults;
    }
    return (held);
}

static int run(int argc, char **argv)
{
    uint32_t held;
    uint32_t missed = 0;

    if (argc < 2 || (strcmp(argv[1], "whole") && strcmp(argv[1], "cut")))
        return (printf("FAIL: give the build whole or cut\n"), 1);
    n.call = strcmp(argv[1], "cut") ? call : nest_cut_call;
    memset(n.reach, 0, sizeof(n.reach));
    held = nest_seeds_held();
    for (uint32_t k = 0; k < REACH_KINDS; k++)
        if (!n.reach[k]) {
            printf("the nest rule reached no input of %s\n", REACH_NAMES[k]);
            missed++;
        }
    if (!missed)
        printf("the nest rule reached each kind of input\n");
    held = missed ? 0 : held;
    printf("the nest rule %s for the %s build: %u seeds hold of %u\n",
        held == nest_seed_count ? "held" : "failed", argv[1], held,
        nest_seed_count);
    return (held == nest_seed_count ? 0 : 1);
}

/*
** Reads the seeds of the file at path: 1 whole number on each line. Gives
** false when the file cannot be read, holds a word that is not a number,
** holds no seed, or holds more than NEST_SEEDS seeds.
*/
static bool nest_read_seeds(const char *path)
{
    FILE *f = fopen(path, "r");
    char word[32];
    char *end;
    bool good = f != nullptr;

    nest_seed_count = 0;
    while (good && fscanf(f, "%31s", word) == 1) {
        good = nest_seed_count < NEST_SEEDS;
        if (good)
            nest_seeds[nest_seed_count++] = strtoull(word, &end, 10);
        good = good && *word >= '0' && *word <= '9' && !*end;
    }
    if (f)
        (void)fclose(f);
    return (good && nest_seed_count > 0);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc < 2 || !nest_read_seeds(argv[1]))
        return (printf("FAIL: give the file of the seeds, then a build or "
            "none\n"), 1);
    return (argc > 2 ? run(argc - 1, argv + 1) : rows_run(run));
}
