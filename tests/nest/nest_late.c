/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/* The cut: call leaves its thread as the thread of the call. */
#define NEST_AS(name) nest_late_##name
#define NEST_FILE_FUNC CUT_CALL_LATE
#include "nest_build.h"

const nest_build_t NEST_LATE = { "late", nest_late_define_func,
    nest_late_call, native_fill_api };
