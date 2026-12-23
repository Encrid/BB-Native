/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The build of the order rule from the header whose set of a toggle checks
** the write grant before the slot: the old order of BB-Wasm.
*/
#include CUT_TOGGLE_ORDER
#include "order_run.h"

const order_build_t ORDER_TOGGLE = { order_run };
