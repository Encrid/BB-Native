/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/* The cut: an unset entry fails another check than its own. */
#define NEST_AS(name) nest_check_##name
#define NEST_OTHER_CHECKS 1
#include "nest_build.h"

const nest_build_t NEST_CHECK = { "check", nest_check_define_func,
    nest_check_call, native_fill_api };
