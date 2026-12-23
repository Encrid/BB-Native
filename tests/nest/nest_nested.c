/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/* The cut: call does not give back the refusal of the call around it. */
#define NEST_AS(name) nest_nested_##name
#define NATIVE_TEST_BUILD 1
#define NATIVE_CUT_NESTED 1
#include "nest_build.h"

const nest_build_t NEST_NESTED = { "nested", nest_nested_define_func,
    nest_nested_call, native_fill_api };
