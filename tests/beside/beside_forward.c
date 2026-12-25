/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The forward cut of the beside rule: the readers of src built with
** NATIVE_CUT_FORWARD, under other names, so no forward of a PE file is read.
*/
#define NATIVE_TEST_BUILD 1
#define BESIDE_AS(name) beside_forward_##name
#define NATIVE_CUT_FORWARD 1
#define native_give_beside beside_forward_give_beside
#define native_read_one beside_forward_read_one
#define native_wanted_at beside_forward_wanted_at
#define native_read_imports beside_forward_read_imports
#define native_add_import beside_forward_add_import
#define native_imports_pe beside_forward_imports_pe
#define native_pe_offset beside_forward_pe_offset
#define native_pe_forwards beside_forward_pe_forwards
#define native_add_suffix beside_forward_add_suffix

#include "beside_files.h"
#include "src/native_beside.c"
#include "src/native_wanted.c"
#include "src/native_imports.c"
#include "src/native_imports_pe.c"
#include "src/native_forwards_pe.c"
