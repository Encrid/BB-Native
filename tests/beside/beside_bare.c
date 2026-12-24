/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The bare cut of the beside rule: the readers of src built with
** NATIVE_CUT_BARE, under other names, so a name of a PE file with no suffix
** stays as it is.
*/
#define NATIVE_TEST_BUILD 1
#define BESIDE_AS(name) beside_bare_##name
#define NATIVE_CUT_BARE 1
#define native_give_beside beside_bare_give_beside
#define native_read_one beside_bare_read_one
#define native_wanted_at beside_bare_wanted_at
#define native_read_imports beside_bare_read_imports
#define native_add_import beside_bare_add_import
#define native_imports_pe beside_bare_imports_pe
#define native_pe_offset beside_bare_pe_offset
#define native_pe_forwards beside_bare_pe_forwards
#define native_add_suffix beside_bare_add_suffix

#include "beside_files.h"
#include "src/native_beside.c"
#include "src/native_wanted.c"
#include "src/native_imports.c"
#include "src/native_imports_pe.c"
#include "src/native_forwards_pe.c"
