/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/* The build that writes the text at the used end, not at a multiple of 8. */
#include CUT_SAY_ALIGN
#define SAY_BUILD SAY_ALIGN
#define SAY_NAME "align"
#include "say_build.h"
