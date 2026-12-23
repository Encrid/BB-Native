/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** A cut build of the call rule: the 8 files of src in 1 source, with other
** names, so they link beside the ones of src. A source sets NEST_AS(name) and
** its cut first, then includes this file 1 time. NEST_INSIDE, NEST_FILE_FUNC
** and NEST_FILE_CHECK can name a cut copy of a file.
** The paths name src itself, not the copy of --branches: 8 copies with their
** probes do not fit in 1 source.
*/
#define native_allocate NEST_AS(native_allocate)
#define native_describe NEST_AS(native_describe)
#define native_find NEST_AS(native_find)
#define native_queued NEST_AS(native_queued)
#define native_holders NEST_AS(native_holders)
#define native_clone NEST_AS(native_clone)
#define native_fail NEST_AS(native_fail)
#define native_refuse NEST_AS(native_refuse)
#define native_tell_failed NEST_AS(native_tell_failed)
#define define_func NEST_AS(define_func)
#define instance_get_func NEST_AS(instance_get_func)
#define call NEST_AS(call)
#define native_fill_api NEST_AS(native_fill_api)
#define native_spawn NEST_AS(native_spawn)
#define native_destroy NEST_AS(native_destroy)
#define native_attach NEST_AS(native_attach)
#define native_detach NEST_AS(native_detach)
#define native_alloc NEST_AS(native_alloc)
#define native_resize NEST_AS(native_resize)
#define native_send NEST_AS(native_send)

#ifndef NEST_INSIDE
    #define NEST_INSIDE "../../src/native_inside.h"
#endif
#ifndef NEST_FILE_FUNC
    #define NEST_FILE_FUNC "../../src/native_func.c"
#endif
#ifndef NEST_FILE_CHECK
    #define NEST_FILE_CHECK "../../src/native_check.c"
#endif

#include NEST_INSIDE
#ifdef NEST_OTHER_CHECKS
    #include "nest_checks.h"
#endif
#include NEST_FILE_CHECK
#include NEST_FILE_FUNC
#include "../../src/native_allocate.c"
#include "../../src/native_ask.c"
#include "../../src/native_load.c"
#include "../../src/native_phase.c"
#include "../../src/native_resize.c"
#include "../../src/native_send.c"

#undef call
#include "nest.h"
