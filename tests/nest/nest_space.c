/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/* The cut: define_func takes each namespace. */
#define NEST_AS(name) nest_space_##name
#define NEST_FILE_FUNC CUT_DEFINE_SPACE
#include "nest_build.h"

const nest_build_t NEST_SPACE = { "space", nest_space_define_func,
    nest_space_call, native_fill_api };
