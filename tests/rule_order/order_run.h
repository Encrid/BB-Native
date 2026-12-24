/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The run of a call of the order rule through the header that the file
** included first: the whole header, or a cut of it.
*/
#ifndef TEST_ORDER_RUN_H
    #define TEST_ORDER_RUN_H

    #include "bridge_native.h"
    #include "bridge_native_column.h"
    #include "order.h"

/*
** Runs the call: a fail of the header jumps back with its check. A has gives
** TWIN_ORDER_TRUE for true.
*/
static uint32_t order_run(void *ctx, const twin_order_call_t *c)
{
    const bridge_api_t *api = ctx;
    bridge_native_cell_t cell = { BRIDGE_NATIVE_AT(c->table, c->row), c->slot,
        c->field, c->width, c->call == TWIN_ORDER_SET };
    bridge_native_column_t s = { c->slot, c->table, c->first, c->count,
        c->field, c->width };
    uint32_t stride;

    if (setjmp(order_fault.back))
        return (order_fault.check);
    if (c->call <= TWIN_ORDER_SET)
        (void)bridge_native_resolve(api, &cell);
    else if (c->call == TWIN_ORDER_HAS)
        return (bridge_native_has(api, c->slot, cell.ab) ? TWIN_ORDER_TRUE
            : 0);
    else if (c->call <= TWIN_ORDER_COLUMN_SET)
        (void)bridge_native_column(api, &s,
            c->call == TWIN_ORDER_COLUMN_SET, &stride);
    else if (c->call == TWIN_ORDER_IS_ON)
        (void)bridge_native_is_on(api, c->slot, c->table, c->row);
    else if (c->call == TWIN_ORDER_SET_TOGGLE)
        bridge_native_set_toggle(api, &(bridge_native_cell_t){
            BRIDGE_NATIVE_AT(c->table, c->row), c->slot, 0, 0, true }, true);
    else
        (void)bridge_native_next_on(api, c->slot, c->table, c->row);
    return (0);
}

#endif
