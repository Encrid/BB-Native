/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The cut copy of src/native_func.c, built with NATIVE_CUT_NESTED: call does
** not give back the refusal of the call around it. Its 3 functions get other
** names, so they link beside the ones of src.
*/
#define BRIDGE_NATIVE_TEST_BUILD 1
#define NATIVE_CUT_NESTED 1
#define define_func nest_cut_define_func
#define instance_get_func nest_cut_instance_get_func
#define call nest_cut_call
#include "../../src/native_func.c"
