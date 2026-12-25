/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/* The cut: native_fail keeps a check that has no name as it is. */
#define NEST_AS(name) nest_known_##name
#define NEST_FILE_CHECK CUT_FAIL_KNOWN
#include "nest_build.h"

const nest_build_t NEST_KNOWN = { "known", nest_known_define_func,
    nest_known_call, native_fill_api };
