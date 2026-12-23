/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/* The cut: native_fail keeps the last check that fails. */
#define NEST_AS(name) nest_last_##name
#define NEST_FILE_CHECK CUT_FAIL_LAST
#include "nest_build.h"

const nest_build_t NEST_LAST = { "last", nest_last_define_func,
    nest_last_call, native_fill_api };
