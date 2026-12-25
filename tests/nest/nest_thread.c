/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/* The cut: native_enter does not ask which thread calls. */
#define NEST_AS(name) nest_thread_##name
#define NEST_INSIDE CUT_ENTER_THREAD
#include "nest_build.h"

const nest_build_t NEST_THREAD = { "thread", nest_thread_define_func,
    nest_thread_call, native_fill_api };
