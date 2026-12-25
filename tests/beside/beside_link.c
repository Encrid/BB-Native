/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The link cut of the beside rule: the files of src that give a library, built
** with NATIVE_CUT_LINK, under other names. A copy then keeps a hard link of a
** relative link, which has no target in the folder of the copy.
*/
#define NATIVE_TEST_BUILD 1
#define BESIDE_AS(name) beside_link_##name
#define NATIVE_CUT_LINK 1
#define native_give_beside beside_link_give_beside
#define native_give_all beside_link_give_all
#define native_give_one beside_link_give_one
#define native_is_library beside_link_is_library
#define native_same_name beside_link_same_name

#include "beside_files.h"
#include "src/native_beside.c"
#include "src/native_siblings.c"
