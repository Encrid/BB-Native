/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The cut copy of src/native_func.c, as the build of cut_nest gives it: call
** does not give back the refusal of the call around it. Its 3 functions get
** other names, so they link beside the ones of src.
*/
#define define_func nest_cut_define_func
#define instance_get_func nest_cut_instance_get_func
#define call nest_cut_call
#include CUT_NEST
