/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/* The cut: native_enter gives 1 for an unset entry. */
#define NEST_AS(name) nest_unset_##name
#define NEST_INSIDE CUT_ENTER_UNSET
#include "nest_build.h"

const nest_build_t NEST_UNSET = { "unset", nest_unset_define_func,
    nest_unset_call, native_fill_api };
