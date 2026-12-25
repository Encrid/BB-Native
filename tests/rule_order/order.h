/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_ORDER_H
    #define TEST_ORDER_H

    #include <setjmp.h>

    #include "twin_order.h"

/* The check that the last call failed, and the jump back from a failed call. */
typedef struct {
    jmp_buf back;
    uint32_t check;
} order_fault_t;

/*
** One build of the header: it runs a call of the order rule on the api, and
** gives 0 when the call passes, or the check that failed. A has gives
** TWIN_ORDER_TRUE for true.
*/
typedef struct {
    uint32_t (*run)(void *api, const twin_order_call_t *c);
} order_build_t;

extern order_fault_t order_fault;
extern const order_build_t ORDER_WHOLE;
extern const order_build_t ORDER_TOGGLE;
extern const order_build_t ORDER_HAS;
extern const order_build_t ORDER_KEPT;

#endif
