/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The cased cut of the beside rule: the files of src that compare names, built
** with NATIVE_CUT_CASE, under other names. A library is then only a file that
** ends with the plain suffix, in its case.
*/
#define NATIVE_TEST_BUILD 1
#define BESIDE_AS(name) beside_cased_##name
#define NATIVE_CUT_CASE 1
#define native_give_beside beside_cased_give_beside
#define native_give_all beside_cased_give_all
#define native_give_one beside_cased_give_one
#define native_is_library beside_cased_is_library
#define native_same_name beside_cased_same_name
#define native_read_one beside_cased_read_one
#define native_wanted_at beside_cased_wanted_at

#include "beside_files.h"
#include "src/native_beside.c"
#include "src/native_siblings.c"
#include "src/native_wanted.c"
