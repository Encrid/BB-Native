/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_NEST_H
    #define TEST_NEST_H

    #include "native_inside.h"

/* A call of an exported function: call of src, or the cut copy of it. */
typedef int (*nest_call_t)(backend_func_t *f, int32_t *status,
    backend_err_t *err);

int define_func(backend_instance_t *i, const backend_entry_t *entry,
    backend_err_t *err);
int call(backend_func_t *f, int32_t *status, backend_err_t *err);
int nest_cut_call(backend_func_t *f, int32_t *status, backend_err_t *err);

#endif
