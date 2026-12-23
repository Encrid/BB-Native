/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The say rule: for each seed 1 to SAY_SEEDS, SAY_CALLS generated calls of
** bridge_native_say and bridge_native_log on a private memory with a
** generated header. After each call the memory must be what the model gives:
** - a level above log_level: no byte changes;
** - a full ring: ring_head + 1, and no other byte changes;
** - else ring_head + 1, and the record at head % ring_len has the barriers,
**   the place, the system, the observer and the level of the header. A say
**   writes its text at the 8-aligned free place, limited to the scratch: a0
**   is the full length (0 when vsnprintf fails), len = min(a0, room - 1),
**   the bytes are the start of the full text, and scratch_used = at + len. A
**   log puts the bytes of its line, and keeps its len, a0 and a1.
** A failed call prints its seed. The rule also fails when the seeds do not
** make each kind of call: a kept line, a dropped level, a full ring, a cut
** text, and an error of vsnprintf.
*/
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rows.h"
#include "say_rule.h"
#include "seeds.h"

constexpr uint32_t SAY_CALLS = 64;
constexpr uint32_t SAY_OWN = 4'096;
constexpr uint32_t SAY_RING = 512;
constexpr uint32_t SAY_SCRATCH = 1'024;
constexpr uint32_t SAY_BIG = 512;

typedef struct {
    bridge_api_t api;
    alignas(8) uint8_t own[SAY_OWN];
    uint64_t state;
} say_world_t;

/* The counts of the kinds of calls that the seeds made. */
typedef struct {
    uint32_t kept;
    uint32_t dropped;
    uint32_t full;
    uint32_t cut;
    uint32_t error;
    uint32_t says;
    uint32_t wides;
    uint32_t logs;
    uint32_t at_level;
    uint32_t log_fits;
    uint32_t log_past;
    uint32_t empty;
} say_seen_t;

static const char *const FORMATS[] = {
    "", "%s", "%s has %u rows and %d left", "%.0sline %u",
    "%.0s%u and %d", "0123456789%.0s"
};
static const char *const WORDS[] = {
    "", "a", "look", "0123456789", "a longer text of more than 32 bytes",
    "ab\tcd"
};
static const wchar_t *const WIDES[] = { L"\xD800", L"wide", L"" };
static seeds_t seeds;
static const char BYTES[] = "the bytes of a line that bridge_native_log puts";

/* Gives the length of the full text, as vsnprintf gives it. */
static int model_text(char *to, const char *format, ...)
{
    va_list values;
    int full;

    va_start(values, format);
    full = vsnprintf(to, SAY_BIG, format, values);
    va_end(values);
    return (full);
}

static uint32_t say_next(say_world_t *w)
{
    uint64_t z = (w->state += 0x9E37'79B9'7F4A'7C15u);

    z = (z ^ (z >> 30)) * 0xBF58'476D'1CE4'E5B9u;
    z = (z ^ (z >> 27)) * 0x94D0'49BB'1331'11EBu;
    return ((uint32_t)((z ^ (z >> 31)) >> 32));
}

/*
** Sets a generated header: 1 to 4 records in the ring, a head of 0 to
** ring_len + 1 records past the tail, a scratch of 0 to 191 bytes with 0 to
** scratch_len bytes used, and random levels and places.
*/
static void make_header(say_world_t *w)
{
    bridge_header_t *h = (bridge_header_t *)w->own;

    h->ring = SAY_RING;
    h->ring_len = 1 + say_next(w) % 4;
    h->ring_tail = say_next(w) % 1'000;
    h->ring_head = h->ring_tail + say_next(w) % (h->ring_len + 2);
    h->scratch = SAY_SCRATCH;
    h->scratch_len = say_next(w) % 192;
    h->scratch_used = h->scratch_len ? say_next(w) % (h->scratch_len + 1) : 0;
    h->log_level = say_next(w) % 8;
    h->barriers = say_next(w);
    h->place = say_next(w);
    h->system = say_next(w);
    h->observer = say_next(w) % 256;
}

/* Writes the record that the model gives into the expected memory. */
static bridge_log_record_t *model_record(uint8_t *want, uint32_t level,
    say_seen_t *seen, bool *taken)
{
    bridge_header_t *h = (bridge_header_t *)want;
    uint32_t head = h->ring_head;
    bridge_log_record_t r;

    *taken = false;
    if (level > h->log_level)
        return (seen->dropped++, nullptr);
    seen->at_level += level == h->log_level;
    h->ring_head = head + 1;
    if (head - h->ring_tail >= h->ring_len)
        return (seen->full++, nullptr);
    *taken = true;
    seen->kept++;
    memcpy(&r, want + h->ring + (head % h->ring_len) * sizeof(r), sizeof(r));
    r.barriers = h->barriers;
    r.place = h->place;
    r.system = h->system;
    r.observer = (uint8_t)h->observer;
    r.level = (uint8_t)level;
    memcpy(want + h->ring + (head % h->ring_len) * sizeof(r), &r, sizeof(r));
    return ((bridge_log_record_t *)(want + h->ring
        + (head % h->ring_len) * sizeof(r)));
}

/*
** The model of a say: full is the length that the libc gives for the text,
** or below 0 on an error. The bytes of the room are free on an error.
*/
static void model_say(uint8_t *want, bool *free_byte, uint32_t level,
    const char *text, int full, say_seen_t *seen)
{
    bridge_header_t *h = (bridge_header_t *)want;
    bool taken;
    bridge_log_record_t *r = model_record(want, level, seen, &taken);
    uint32_t used = (h->scratch_used + 7u) & ~7u;
    uint32_t at = used < h->scratch_len ? used : h->scratch_len;
    uint32_t room = h->scratch_len - at;
    uint32_t most = room ? room - 1 : 0;
    uint32_t a0 = full < 0 ? 0 : (uint32_t)full;
    uint32_t len = a0 < most ? a0 : most;

    if (!taken)
        return;
    seen->cut += a0 > len;
    seen->error += full < 0;
    seen->empty += full == 0;
    r->text = h->scratch + at;
    r->arg[0] = a0;
    r->arg[1] = 0;
    r->len = len;
    h->scratch_used = at + len;
    for (uint32_t k = 0; full < 0 && k < room; k++)
        free_byte[h->scratch + at + k] = true;
    if (full >= 0 && len)
        memcpy(want + h->scratch + at, text, len);
    if (full >= 0 && room)
        want[h->scratch + at + len] = 0;
}

/* The model of a log: the record of the line, and the bytes put if room. */
static void model_log(uint8_t *want, uint32_t level, uint32_t len,
    uint32_t a0, uint32_t a1, say_seen_t *seen)
{
    bridge_header_t *h = (bridge_header_t *)want;
    bool taken;
    bridge_log_record_t *r = model_record(want, level, seen, &taken);
    uint32_t used = (h->scratch_used + 7u) & ~7u;
    bool fits = used <= h->scratch_len && len <= h->scratch_len - used;

    if (!taken)
        return;
    seen->log_fits += fits;
    seen->log_past += !fits;
    r->text = fits ? h->scratch + used : 0;
    if (fits && len)
        memcpy(want + h->scratch + used, BYTES, len);
    if (fits)
        h->scratch_used = used + len;
    r->len = len;
    r->arg[0] = a0;
    r->arg[1] = a1;
}

/* Makes and checks one call. Gives the first byte that differs, or -1. */
static int one_call(say_world_t *w, const say_build_t *b, say_seen_t *seen,
    char *what)
{
    static uint8_t want[SAY_OWN];
    static bool free_byte[SAY_OWN];
    static char text[SAY_BIG];
    uint32_t kind = say_next(w) % 10;
    uint32_t level = say_next(w) % 8;
    const char *format = FORMATS[say_next(w) % 6];
    const char *s = WORDS[say_next(w) % 6];
    const wchar_t *wide = WIDES[say_next(w) % 3];
    uint32_t u = say_next(w);
    int d = (int)say_next(w);
    uint32_t len = say_next(w) % (uint32_t)sizeof(BYTES);
    uint32_t a0 = say_next(w);
    uint32_t a1 = say_next(w);
    int full;

    make_header(w);
    memcpy(want, w->own, SAY_OWN);
    memset(free_byte, 0, sizeof(free_byte));
    seen->says += kind < 6;
    seen->wides += kind >= 6 && kind < 8;
    seen->logs += kind >= 8;
    if (kind < 6) {
        full = model_text(text, format, s, u, d);
        sprintf(what, "say level %u, format \"%s\"", level, format);
        model_say(want, free_byte, level, text, full, seen);
        b->say(&w->api, level, format, s, u, d);
    } else if (kind < 8) {
        full = model_text(text, "%ls", wide);
        sprintf(what, "say level %u, wide text %u", level,
            (uint32_t)(wide == WIDES[0] ? 0 : wide == WIDES[1] ? 1 : 2));
        model_say(want, free_byte, level, text, full, seen);
        b->wide(&w->api, level, wide);
    } else {
        sprintf(what, "log level %u, len %u", level, len);
        model_log(want, level, len, a0, a1, seen);
        b->log(&w->api, level, BYTES, len, a0, a1);
    }
    for (uint32_t k = 0; k < SAY_OWN; k++)
        if (!free_byte[k] && want[k] != w->own[k])
            return ((int)k);
    return (-1);
}

/* Gives the name of the field of the header or record at a byte. */
static const char *say_place(const say_world_t *w, uint32_t k)
{
    const bridge_header_t *h = (const bridge_header_t *)w->own;
    uint32_t i;

    if (k < sizeof(bridge_header_t))
        return (k == offsetof(bridge_header_t, ring_head) ? "ring_head"
            : k == offsetof(bridge_header_t, scratch_used) ? "scratch_used"
            : "a byte of the header");
    if (k >= SAY_SCRATCH)
        return ("a byte of the scratch");
    if (k < SAY_RING)
        return ("a byte before the ring");
    i = (k - SAY_RING) % (uint32_t)sizeof(bridge_log_record_t);
    (void)h;
    return (i < 4 ? "record barriers" : i < 8 ? "record place"
        : i < 12 ? "record system" : i == 12 ? "record observer"
        : i == 13 ? "record level" : i < 16 ? "record pad"
        : i < 20 ? "record text" : i < 24 ? "record len"
        : i < 28 ? "record a0" : "record a1");
}

static bool seed_holds(const say_build_t *b, uint64_t seed, say_seen_t *seen)
{
    static say_world_t w;
    static char what[SAY_BIG];
    bool held = true;
    int k;

    memset(&w, 0, sizeof(w));
    w.api.private_base = w.own;
    w.state = seed;
    for (uint32_t k0 = 0; k0 < SAY_OWN; k0++)
        w.own[k0] = (uint8_t)say_next(&w);
    for (uint32_t i = 0; i < SAY_CALLS; i++) {
        k = one_call(&w, b, seen, what);
        if (k >= 0 && held)
            printf("seed %llu: input %u: %s: %s at byte %d is not what the "
                "model gives\n", (unsigned long long)seed, i, what,
                say_place(&w, (uint32_t)k), k);
        held &= k < 0;
    }
    return (held);
}

static const say_build_t *const BUILDS[] = {
    &SAY_WHOLE, &SAY_LEVEL, &SAY_FULL, &SAY_ERROR, &SAY_ROOM, &SAY_ALIGN,
    &SAY_CLAMP, &SAY_USED, &SAY_A0, &SAY_SYSTEM, &SAY_A1, &SAY_LENGTH, &SAY_KEEP
};

/*
** A row gives the name of a build: whole is the header as it is, each other
** name a header with 1 cut. Gives 1 when a seed fails the rule.
*/
static int run(int argc, char **argv)
{
    const char *name = argc > 1 ? argv[1] : "whole";
    const say_build_t *b = nullptr;
    say_seen_t seen = { 0 };
    uint32_t held = 0;
    bool each;

    for (uint32_t i = 0; i < sizeof(BUILDS) / sizeof(*BUILDS); i++)
        if (!strcmp(BUILDS[i]->name, name))
            b = BUILDS[i];
    if (!b)
        return (printf("FAIL: give the name of a build\n"), 1);
    for (uint32_t k = 0; k < seeds.count; k++)
        held += seed_holds(b, seeds.at[k], &seen);
    each = seen.kept && seen.dropped && seen.full && seen.cut && seen.error
        && seen.says && seen.wides && seen.logs && seen.at_level
        && seen.log_fits && seen.log_past && seen.empty;
    if (!each)
        printf("the seeds made %u kept, %u dropped, %u full, %u cut, %u "
            "error, %u say, %u wide, %u log, %u at the level, %u fitted log, "
            "%u log past the scratch and %u empty calls, and the rule needs "
            "each\n", seen.kept, seen.dropped, seen.full, seen.cut,
            seen.error, seen.says, seen.wides, seen.logs, seen.at_level,
            seen.log_fits, seen.log_past, seen.empty);
    else
        printf("the say rule reached each kind of input\n");
    printf("the say rule %s for the %s build: %u seeds hold of %u\n",
        held == seeds.count && each ? "held" : "failed", b->name, held,
        seeds.count);
    return (held == seeds.count && each ? 0 : 1);
}

static int run_row(int argc, char **argv)
{
    (void)run(argc, argv);
    return (0);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc < 2 || !seeds_read(&seeds, argv[1]))
        return (printf("FAIL: give the file of the seeds, then a build or none\n"),
            1);
    return (argc > 2 ? run(argc - 1, argv + 1) : rows_run(run_row));
}
