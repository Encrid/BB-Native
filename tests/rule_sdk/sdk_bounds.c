/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/* The build with an arena check that does not check the length. */
#include CUT_BOUNDS
#include "sdk_rule.h"

SDK_BUILD(SDK_BOUNDS);
