/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/* The build of the call rule that is src as it is. */
#include "nest.h"

int define_func(backend_instance_t *i, const backend_entry_t *entry,
    backend_err_t *err);
int call(backend_func_t *f, int32_t *status, backend_err_t *err);

const nest_build_t NEST_WHOLE = { "whole", define_func, call,
    native_fill_api };
