/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/* The cut: a refused entry gives 0, and the module runs on. */
#define NEST_AS(name) nest_run_on_##name
#define NATIVE_TEST_BUILD 1
#define NATIVE_CUT_RUN_ON 1
#include "nest_build.h"

const nest_build_t NEST_RUN_ON = { "run-on", nest_run_on_define_func,
    nest_run_on_call, native_fill_api };
