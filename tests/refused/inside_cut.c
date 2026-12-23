/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "native_cut_adopt.h"
#include "native_cut_case.h"
#include "native_cut_length.h"

bool longer(void)
{
    return (NATIVE_LONGER || NATIVE_ANY_BLOCK || NATIVE_CASED);
}
