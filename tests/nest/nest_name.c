/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/* The cut: define_func keeps a name that is not in the table. */
#define NEST_AS(name) nest_name_##name
#define NEST_FILE_FUNC CUT_DEFINE_NAME
#include "nest_build.h"

const nest_build_t NEST_NAME = { "name", nest_name_define_func,
    nest_name_call, native_fill_api };
