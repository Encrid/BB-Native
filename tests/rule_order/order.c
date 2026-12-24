/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The order rule of tests/twin/order/twin_order.h on the header of BB-Native:
** for each seed of the file {seeds}, each generated call fails the first of
** its checks that fail. BB-Wasm runs the same rule on its accessors. A row
** gives a build: whole runs the header as it is, and toggle the header whose
** set of a toggle checks the write grant first. The builds has and kept read
** the bits of a message type, which has no cells: these are the 16 bytes before
** the shared memory, and here they lead to bits that are all on.
*/
#include <stdio.h>
#include <string.h>

#include "bridge_native_api.h"
#include "order.h"
#include "rows.h"
#include "seeds.h"

order_fault_t order_fault;
static seeds_t seeds;

static void order_fail(const bridge_api_t *api, uint32_t check)
{
    (void)api;
    order_fault.check = check;
    longjmp(order_fault.back, 1);
}

static int run(int argc, char **argv)
{
    static const order_build_t *const builds[] = { &ORDER_WHOLE, &ORDER_TOGGLE,
        &ORDER_HAS, &ORDER_KEPT };
    static const char *const names[] = { "whole", "toggle", "has",
        "kept" };
    static alignas(8) uint8_t priv[TWIN_ORDER_PRIVATE];
    static alignas(16) uint8_t memory[16 + TWIN_ORDER_SHARED + 16];
    const uint32_t trap = TWIN_ORDER_SHARED;
    uint8_t *shared = memory + 16;
    static twin_order_tally_t tally;
    bridge_api_t api = { .fail = order_fail, .private_base = priv,
        .shared_base = shared };
    twin_order_world_t w = { .priv = priv, .shared = shared };
    const order_build_t *b = nullptr;
    uint32_t fail = 0;

    for (uint32_t k = 0; argc > 1 && k < 4; k++)
        if (!strcmp(argv[1], names[k]))
            b = builds[k];
    if (!b)
        return (printf("FAIL: give the name of a build\n"), 1);
    memcpy(memory, &trap, sizeof(trap));
    memset(shared + trap, 0xFF, 16);
    memset(&tally, 0, sizeof(tally));
    for (uint32_t k = 0; k < seeds.count; k++)
        fail += (uint32_t)twin_order_seed(&w, seeds.at[k], b->run, &api,
            &tally);
    fail += twin_order_missed(&tally);
    printf("the order of the checks: %u seeds, %u calls, %u fail\n",
        seeds.count, tally.calls, fail);
    return (fail != 0);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc < 2 || !seeds_read(&seeds, argv[1]))
        return (printf("FAIL: give the file of the seeds, then a build or "
            "none\n"), 1);
    return (argc > 2 ? run(argc - 1, argv + 1) : rows_run(run));
}
